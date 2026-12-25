// Aquario: a live background of cells.
// Builds natively (make run) and to WebAssembly (make web).
#include "raylib.h"
#include <math.h>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>
#endif

#define WATER (Color){ 234, 244, 244, 255 }   // keep in sync with site/index.html
#define GRID  (Color){ 219, 226, 226, 255 }
#define INK   (Color){ 28, 43, 43, 255 }

// Sizes are in CSS pixels, or relative to a cell's radius where noted.
#define CELL_RADIUS  17
#define GRID_SPACING 40
#define ARM_COUNT    12
#define ARM_POINTS   12
#define ARM_LENGTH   0.5f    // x radius
#define ARM_WIDTH    0.14f   // x radius
#define ARM_SWING    0.13f   // x radius, how far the squiggle goes sideways
#define ARM_SPEED    3.0f    // how fast the squiggles wave, 0 stops them
#define ARM_SPIN     0.3f    // how fast the arms circle the body, in radians per second

#define NAME_SIZE    20      // multiples of 10 look sharpest with raylib's font
#define OTHER_INFO_SIZE 10   // font size of the rest of the information

#define CELL_SPEED   30      // typical wandering speed, CSS pixels per second
#define DAMPING      0.7f    // how fast a wandering cell forgets its velocity:
                             // large = jittery, small = long smooth curves
#define CHASE_SPEED  60      // CSS pixels per second, when going after food
#define TURN_RATE    3.0f    // how quickly a chasing cell turns towards its food
#define BOUNCE       0.8f    // 1 = cells bounce off at full speed, 0 = no bounce

// Hunger of the cells that don't set their own in cells.h: { mean, spread }
#define APPETITE     (Range){ 2, 0 }    // pieces of food it takes to get full
#define FULL_TIME    (Range){ 20, 5 }   // seconds until hungry again: 8 to 16

#define FOOD_RATE    0.8f    // average per second, per million square CSS pixels
#define FOOD_RADIUS  4
#define FOOD_MARGIN  20      // no food this close to the walls: cells can't reach it
#define FOOD_COLOR   (Color){ 214, 110, 80, 255 }
#define MAX_FOOD     20
#define STARTING_FOODS 5


typedef struct { float mean, spread; } Range;   // uniform on mean +- spread

typedef struct {
    const char *name;   // shown on hover
    Vector2 pos;     // CSS pixels
    Vector2 vel;     // CSS pixels per second
    float radius;
    float spin;      // spin speed
    float chase_spin; // spin when hungry
    float phase;     // so that cells don't wave in unison
    Color color;
    float shift;     // degrees of hue per second
    float speed;     // typical wandering speed, CSS pixels per second
    float chase_speed; // typical chase speed, pixels per second!
    Range appetite;  // pieces of food it takes to get full
    Range fullTime;  // seconds it then stays full
    int toEat;       // pieces left to eat before it is full
    float fullFor;   // seconds until hungry; 0 = hungry now
} Cell;

typedef struct {
    Vector2 pos;     // CSS pixels
    float age;       // seconds since it appeared
} Food;

#include "cells.h"   // the list of cells
enum { CELL_COUNT = sizeof cells / sizeof cells[0] };

static float width = 960, height = 600;   // tank size in CSS pixels
static float scale = 1;                   // device pixels per CSS pixel
static float elapsed = 0;
static Vector2 mouse = { -1000, -1000 };  // CSS pixels; starts far from any cell

static Food food[MAX_FOOD];               // only the first foodCount are in use
static int foodCount = 0;
static float foodClock;                   // counts down to the next food

// Distance from a cell's center to the tips of its arms.
static float Reach(const Cell *c)
{
    return c->radius*(1 + ARM_LENGTH);
}

// Uniform on (0, 1]. Zero is left out so that its logarithm is finite.
static float RandomUniform(void)
{
    return GetRandomValue(1, 1000000)/1000000.0f;
}

// Exponential with mean 1.
static float RandomExponential(void)
{
    return -logf(RandomUniform());
}

// Uniform with mean 0 and variance 1. Many of these added up look normal, by
// the central limit theorem.
static float RandomNoise(void)
{
    return sqrtf(3)*(2*RandomUniform() - 1);
}

// Uniform between mean - spread and mean + spread.
static float RandomAround(Range r)
{
    return r.mean + r.spread*(2*RandomUniform() - 1);
}

// How many pieces of food the cell wants this time: a whole number, at least 1.
static int RandomMeal(const Cell *c)
{
    return (int)fmaxf(1, roundf(RandomAround(c->appetite)));
}

// Fill in whatever cells.h left out. C sets missing fields to zero.
static void InitCells(void)
{
    for (int i = 0; i < CELL_COUNT; i++) {
        Cell *c = &cells[i];
        c->phase = 2.4f*i;
        if (c->radius == 0) c->radius = CELL_RADIUS;
        if (c->pos.x == 0 && c->pos.y == 0) {
            c->pos = (Vector2){ 
                (float)GetRandomValue(0, (int)width),
                (float)GetRandomValue(0, (int)height),
            };
        }
        
        if (c->spin == 0) c->spin = ARM_SPIN;
        if (c->chase_spin == 0) c->chase_spin = c->spin;

        if (c->speed == 0) c->speed = CELL_SPEED;
        if (c->chase_speed == 0) c->chase_speed = CHASE_SPEED;
        if (c->appetite.mean == 0) c->appetite = APPETITE;
        if (c->fullTime.mean == 0) c->fullTime = FULL_TIME;
        c->toEat = RandomMeal(c);
    }
}

static void addFood(void){
    if (foodCount == MAX_FOOD) return;
    float w = fmaxf(0, width - 2*FOOD_MARGIN);
    float h = fmaxf(0, height - 2*FOOD_MARGIN);
    food[foodCount++] = (Food){
            .pos = { FOOD_MARGIN + w*RandomUniform(), FOOD_MARGIN + h*RandomUniform() },
    };
}

static void InitFood(void)
{   
    for (int i = 0; i < STARTING_FOODS; i++){
        addFood();
    }
    foodClock = RandomExponential();
}


static void RemoveFood(int i)
{     
    food[i] = food[--foodCount];   // the last one takes its place
}

// Food is a Poisson process in space and time: what appears in one region says
// nothing about other regions or other moments. The waits are independent
// exponentials, and each position is uniform over the tank.
static void UpdateFood(float dt)
{
    float w = fmaxf(0, width - 2*FOOD_MARGIN);
    float h = fmaxf(0, height - 2*FOOD_MARGIN);

    for (int i = foodCount - 1; i >= 0; i--) {
        food[i].age += dt;
        // A resize can leave food outside the tank.
        if (food[i].pos.x > FOOD_MARGIN + w || food[i].pos.y > FOOD_MARGIN + h) RemoveFood(i);
    }

    // A bigger tank runs the clock faster, so the rate per area is constant.
    foodClock -= FOOD_RATE*(w*h/1e6f)*dt;
    while (foodClock <= 0) {
        foodClock += RandomExponential();
        addFood();
    }
}

// Index of the food closest to p, or -1 if there is none.
static int NearestFood(Vector2 p)
{
    int nearest = -1;
    float best = INFINITY;
    for (int i = 0; i < foodCount; i++) {
        float d = hypotf(food[i].pos.x - p.x, food[i].pos.y - p.y);
        if (d < best) { best = d; nearest = i; }
    }
    return nearest;
}

static bool IsHungry(const Cell *c)
{
    return c->fullFor <= 0;
}

static float Velocity(const Cell *c) {
    return sqrtf(c->vel.x * c->vel.x + c->vel.y * c->vel.y);
}

static void Eat(Cell *c, int i)
{
    RemoveFood(i);
    if (--c->toEat > 0) return;   // still hungry
    c->fullFor = RandomAround(c->fullTime);
    c->toEat = RandomMeal(c);     // for the next time it gets hungry
}

// Brownian motion with damping: keep part of the old velocity, add random noise.
//   v_new = v_old*exp(-DAMPING*dt) + noise
// The noise grows like sqrt(dt), as in Brownian motion.
static void Wander(Cell *c, float dt)
{
    float keep = expf(-DAMPING*dt);
    float noise = c->speed*sqrtf(DAMPING*dt);
    c->vel.x = c->vel.x*keep + noise*RandomNoise();
    c->vel.y = c->vel.y*keep + noise*RandomNoise();
}

// Eat food number i if the body touches it, otherwise turn towards it.
static void Chase(Cell *c, int i, float dt)
{
    float dx = food[i].pos.x - c->pos.x, dy = food[i].pos.y - c->pos.y;
    float distance = hypotf(dx, dy);
    if (distance < c->radius + FOOD_RADIUS) { Eat(c, i); return; }

    // Close a fraction of the gap between the current and the wanted velocity,
    // which makes cells curve towards food instead of snapping to it.
    float blend = fminf(1, TURN_RATE*dt);
    c->vel.x += (c->chase_speed*dx/distance - c->vel.x)*blend;
    c->vel.y += (c->chase_speed*dy/distance - c->vel.y)*blend;
}

static void UpdateCell(Cell *c, float dt)
{
    c->fullFor = fmaxf(0, c->fullFor - dt);
    int i = IsHungry(c) ? NearestFood(c->pos) : -1;
    if (i >= 0) Chase(c, i, dt);
    else Wander(c, dt);
    c->pos.x += c->vel.x*dt;
    c->pos.y += c->vel.y*dt;

    // Turn back when the body hits a wall. Clamping also brings back a cell
    // that a resize left outside the tank.
    float r = c->radius;
    if (c->pos.x > width - r)  { c->pos.x = width - r;  c->vel.x = -fabsf(c->vel.x); }
    if (c->pos.x < r)          { c->pos.x = r;          c->vel.x = fabsf(c->vel.x); }
    if (c->pos.y > height - r) { c->pos.y = height - r; c->vel.y = -fabsf(c->vel.y); }
    if (c->pos.y < r)          { c->pos.y = r;          c->vel.y = fabsf(c->vel.y); }
}

// If two bodies touch, push them apart and bounce them off each other. Arms may
// overlap.
static void Collide(Cell *a, Cell *b)
{
    float dx = b->pos.x - a->pos.x, dy = b->pos.y - a->pos.y;
    float distance = hypotf(dx, dy);
    float overlap = a->radius + b->radius - distance;
    if (overlap <= 0) return;

    // Unit vector from a to b. If they coincide, any direction will do.
    Vector2 n = distance > 0 ? (Vector2){ dx/distance, dy/distance } : (Vector2){ 1, 0 };

    // Mass is proportional to area, so the smaller cell moves more.
    float ma = a->radius*a->radius, mb = b->radius*b->radius;
    float shareA = mb/(ma + mb), shareB = ma/(ma + mb);

    a->pos.x -= n.x*overlap*shareA;
    a->pos.y -= n.y*overlap*shareA;
    b->pos.x += n.x*overlap*shareB;
    b->pos.y += n.y*overlap*shareB;

    // How fast they approach along n. Negative means already separating.
    float approach = (a->vel.x - b->vel.x)*n.x + (a->vel.y - b->vel.y)*n.y;
    if (approach <= 0) return;

    float kick = (1 + BOUNCE)*approach;
    a->vel.x -= n.x*kick*shareA;
    a->vel.y -= n.y*kick*shareA;
    b->vel.x += n.x*kick*shareB;
    b->vel.y += n.y*kick*shareB;
}


static void DrawTankGrid(void)
{
    int w = GetScreenWidth(), h = GetScreenHeight();
    int line = (int)fmaxf(1, roundf(scale));
    for (int i = 1; i*GRID_SPACING < width; i++)
        DrawRectangle((int)(i*GRID_SPACING*scale), 0, line, h, GRID);
    for (int i = 1; i*GRID_SPACING < height; i++)
        DrawRectangle(0, (int)(i*GRID_SPACING*scale), w, line, GRID);
}

static void DrawFood(const Food *f)
{
    float grow = fminf(1, f->age/0.3f);   // pops in over 0.3 seconds
    DrawCircleV((Vector2){ f->pos.x*scale, f->pos.y*scale }, FOOD_RADIUS*grow*scale, FOOD_COLOR);
}


static void DrawStraightArm(Vector2 center, float r, float angle, Color color){
    const float dx = cosf(angle), dy = sinf(angle);
    const float base = r*0.95f;
    const float along = r*(0.95f + ARM_LENGTH);
    Vector2 p_0 = {center.x + base*dx, center.y + base*dy};
    Vector2 p_1 = {center.x + along*dx, center.y + along*dy};

    DrawLineEx(p_0, p_1, r*ARM_WIDTH, color);
}

// Rotate a color around the color wheel, keeping its saturation and brightness.
static Color ShiftHue(Color color, float degrees)
{
    Vector3 hsv = ColorToHSV(color);   // x = hue, y = saturation, z = value
    float hue = fmodf(hsv.x + degrees, 360);
    if (hue < 0) hue += 360;
    return ColorFromHSV(hue, hsv.y, hsv.z);
}

static void DrawCell(const Cell *c)
{
    Vector2 p = { c->pos.x*scale, c->pos.y*scale };
    float r = c->radius*scale;
    Color color = ShiftHue(c->color, c->shift*elapsed);

    float spin_speed = IsHungry(c) ? c->chase_spin : c->spin;

    for (int i = 0; i < ARM_COUNT; i++)
        DrawStraightArm(p,r,2*PI*i/ARM_COUNT + spin_speed*elapsed, color);
    DrawCircleV(p, r, color);

    // The pupils look where the cell is going.
    float speed = fmaxf(hypotf(c->vel.x, c->vel.y), 0.001f);
    Vector2 look = { 0.1f*r*c->vel.x/speed, 0.1f*r*c->vel.y/speed };
    // Vector2 look = { 0.1f*r*random_dx, 0.1f*r*random_dy };
    for (int side = -1; side <= 1; side += 2) {
        Vector2 eye = { p.x + side*0.36f*r, p.y - 0.15f*r };
        DrawCircleV(eye, 0.33f*r, RAYWHITE);
        DrawCircleV((Vector2){ eye.x + look.x, eye.y + look.y }, 0.14f*r, INK);
    }
}

// Index of the cell under the mouse (arms included), or -1 if there is none.
static int HoveredCell(void)
{
    for (int i = CELL_COUNT - 1; i >= 0; i--)   // backwards: the last is on top
        if (CheckCollisionPointCircle(mouse, cells[i].pos, Reach(&cells[i]))) return i;
    return -1;
}

static void DrawCellInfo(const Cell *c){
    int name_size = (int)(NAME_SIZE*scale);
    int info_size = (int)(OTHER_INFO_SIZE*scale);

    int pad = (int)(6*scale);    // between the border and the text
    int gap = (int)(4*scale);    // between lines, and between box and cell

    const char* speed_info = TextFormat("speed: %.0f", Velocity(c));
    const char* hungry_info = IsHungry(c) ? TextFormat("hungry: %d to eat", c->toEat)
                                          : TextFormat("full: %.0f s", ceilf(c->fullFor));

    // The box fits the widest line.
    int text_width = MeasureText(c->name, name_size);
    text_width = (int)fmaxf(text_width, MeasureText(speed_info, info_size));
    text_width = (int)fmaxf(text_width, MeasureText(hungry_info, info_size));
    int w = text_width + 2*pad;
    int h = name_size + 2*(gap + info_size) + 2*pad;

    // Centered above the cell, or below it if there is no room above.
    int x = (int)(c->pos.x*scale) - w/2;
    int y = (int)((c->pos.y - Reach(c))*scale) - gap - h;
    if (y < 0) y = (int)((c->pos.y + Reach(c))*scale) + gap;
    if (x > GetScreenWidth() - w) x = GetScreenWidth() - w;   // stay inside the tank
    if (x < 0) x = 0;

    DrawRectangle(x, y, w, h, RAYWHITE);
    DrawRectangleLinesEx((Rectangle){ x, y, w, h }, scale, INK);

    // Write the lines from top to bottom, moving y down after each one.
    x += pad;
    y += pad;
    DrawText(c->name, x, y, name_size, INK);
    y += name_size + gap;
    DrawText(speed_info, x, y, info_size, INK);
    y += info_size + gap;
    DrawText(hungry_info, x, y, info_size, INK);
}

#ifdef __EMSCRIPTEN__
// The canvas is behind the page and gets no mouse events, so the browser calls
// this for the whole window instead (registered in main).
static bool OnMouse(int type, const EmscriptenMouseEvent *e, void *userData)
{
    (void)userData;
    if (type == EMSCRIPTEN_EVENT_MOUSELEAVE) mouse = (Vector2){ -1000, -1000 };
    else mouse = (Vector2){ (float)e->clientX, (float)e->clientY };
    return false;   // false = let the page handle the event too
}
#endif

// Match the drawing buffer to the canvas. Returns true if the size changed.
static bool SyncSize(void)
{
#ifdef __EMSCRIPTEN__
    double w, h;
    emscripten_get_element_css_size("#canvas", &w, &h);
    // Past 2x the extra pixels cost a lot and show little.
    scale = fminf((float)emscripten_get_device_pixel_ratio(), 2);
    width = (float)w;
    height = (float)h;
    int pw = (int)(width*scale), ph = (int)(height*scale);
    if (pw < 1 || ph < 1) return false;
    if (pw == GetScreenWidth() && ph == GetScreenHeight()) return false;
    SetWindowSize(pw, ph);
    return true;
#else
    width = (float)GetScreenWidth();
    height = (float)GetScreenHeight();
    mouse = GetMousePosition();
    return IsWindowResized();
#endif
}

static bool ReducedMotion(void)
{
#ifdef __EMSCRIPTEN__
    return EM_ASM_INT({ return Module.reducedMotion.matches ? 1 : 0; });
#else
    return false;
#endif
}

static void Frame(void)
{
    static bool drawnStill = false;
    bool resized = SyncSize();
    bool still = ReducedMotion();

    // Clamped so that returning to a hidden tab doesn't cause a jump.
    float dt = still ? 0 : fminf(GetFrameTime(), 0.05f);
    elapsed += dt;
    UpdateFood(dt);
    for (int i = 0; i < CELL_COUNT; i++) UpdateCell(&cells[i], dt);
    for (int i = 0; i < CELL_COUNT; i++)
        for (int j = i + 1; j < CELL_COUNT; j++) Collide(&cells[i], &cells[j]);

    // Visitors who ask for less motion get a still picture, redrawn only when
    // the size or the hovered cell changes.
    if (still && drawnStill && !resized) return;
    drawnStill = still;
    int hovered = HoveredCell();

    
    BeginDrawing();
    ClearBackground(WATER);
    DrawTankGrid();
    DrawFPS(0.9f*width*scale,0.1*height*scale);
    for (int i = 0; i < foodCount; i++) DrawFood(&food[i]);
    for (int i = 0; i < CELL_COUNT; i++) DrawCell(&cells[i]);
    if (hovered >= 0) DrawCellInfo(&cells[hovered]);
    EndDrawing();
}

int main(void)
{
    SetTraceLogLevel(LOG_WARNING);
#ifdef __EMSCRIPTEN__
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow((int)width, (int)height, "aquario");
    SyncSize();    // learn the tank's size before placing cells in it
    InitCells();
    InitFood();
    emscripten_set_mousemove_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, NULL, false, OnMouse);
    emscripten_set_mouseleave_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, NULL, false, OnMouse);
    emscripten_set_main_loop(Frame, 0, true);   // 0 = requestAnimationFrame
#else
    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT);
    InitWindow((int)width, (int)height, "aquario");
    InitCells();
    InitFood();
    while (!WindowShouldClose()) Frame();
    CloseWindow();
#endif
    return 0;
}
