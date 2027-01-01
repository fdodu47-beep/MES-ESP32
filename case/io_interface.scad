// Interface between the MES pro console (mes_console.scad) and its IO module (connector_plate.scad) – DoeKlong
// Everything the case needs to know about the IO module is here, and nothing else. A new or changed IO module only
// has to keep these values; then the tray and the panel stay as they are and need not be printed again.
// Plate frame: x across (seen from the front of the console), y up, z into the case; origin = window centre on the
// inner face of the rear wall.
//
//  - window in the rear wall: PW - 2 * if_ov by PH - 2 * if_ov, and a frame round it on the inside, if_fr high, with a
//    recess PW x PH (+ if_gap) in which the plate lies
//  - two ears at the plate ends, 45 degree slope, each screwed with M3 x 6 into the frame (x = +-if_scr_x)
//  - two feet on the module: M3 x 8 from below through the case floor, at if_feet ([x, z]); the floor top is at
//    y = if_floor_y, the feet end 0.2 above it
//  - room for the module behind the plate (the console keeps its own parts out of it): x within if_room_x, from the
//    floor up to y = if_room[i][2] for z between if_room[i][0] and if_room[i][1] (deeper in, the display board is above)

PW = 140; PH = 34;           // plate outline (interface 2, 30.12.2026: 140 wide for a third USB socket)
if_ov = 4;                   // plate overlaps the window all round
if_fr = 3;                   // frame height = recess depth = plate thickness at the rim
if_gap = 0.3;
if_ear = 8; if_ear_t = 2.5; if_ear_h = 12;
if_scr_x = PW / 2 + 3 + if_ear / 2;
if_feet = [[-63, 81], [11, 81]];
if_floor_y = -18.6;
if_room_x = [-74, 74];
if_room = [[0, 40, 20], [40, 90, 2]];
// interface 2: the console's display bars come down into the first range in two strips, x -39..-31 and 52.7..60.7
// (plate frame); there the room ends at y = 8 (at z = 40) to y = 11 (at the wall)
if_bar_x = [[-39, -31], [52.7, 60.7]]; if_bar_y = 8;
