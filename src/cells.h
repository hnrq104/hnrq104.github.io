// Everyone in the tank. To add a cell, copy a line and change it.
//
//   .name     shown on hover
//   .color    body and arms: { red, green, blue, 255 }
//   .accent   second color, used by the pattern
//   .pattern  SOLID, SPOTS, STRIPES or RINGS
//   .shift    color shift: degrees around the color wheel per second
//             (10 = back to the start after 36 s; greys have no hue to shift)
//
// Optional, chosen for you when left out:
//   .radius   size (CELL_RADIUS)
//   .pos      starting place (random)
//   .speed    typical wandering speed (CELL_SPEED)
//
// Hunger, also optional. Each is { mean, spread }, and a new value is drawn
// every time, uniformly between mean - spread and mean + spread:
//   .appetite pieces of food it takes to get full (APPETITE)
//   .fullTime seconds it then stays full (FULL_TIME)

static Cell cells[] = {
    { .name = "A", .color = { 120, 190, 180, 255 }, .pattern = SPOTS, .shift = 10,
      .pos = { 100, 100 } },
    // always hungry: eats a lot, and is soon back for more
    { .name = "B", .color = { 235, 150, 130, 255 }, .pattern = STRIPES,
      .appetite = { 4, 1 }, .fullTime = { 5, 2 } },
    // one bite lasts a long time
    { .name = "C", .color = { 150, 140, 210, 255 }, .pattern = RINGS, .shift = -20,
      .fullTime = { 45, 10 } },
    // big and slow
    { .name = "D", .color = { 225, 185,  90, 255 }, .radius = 24,
      .speed = 15, .appetite = { 2, 1 }, .fullTime = { 20, 5 } },
};
