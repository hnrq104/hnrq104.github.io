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
//   .vel      speed (random direction)

static Cell cells[] = {
    { .name = "A", .color = { 120, 190, 180, 255 }, .pattern = SPOTS, .shift = 10,
      .pos = { 100, 100 }, .vel = { 15, 12 } },
    { .name = "B", .color = { 235, 150, 130, 255 }, .pattern = STRIPES },
    { .name = "C", .color = { 150, 140, 210, 255 }, .pattern = RINGS, .shift = -20 },
    { .name = "D", .color = { 225, 185,  90, 255 }, .radius = 24 },
};
