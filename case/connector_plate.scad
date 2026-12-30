// Connector plate for the MES pro console (mes_console.scad) – DoeKlong. DRAFT, measurements still to confirm.
// A separate plate for MIDI IN/OUT, AUDIO IN/OUT and USB that goes into a window in the rear wall from inside.
// The jacks are soldered to a perfboard that is screwed to four posts on the back of the plate, so plate, jacks
// and board come out as one unit. Two ears at the ends lie on a frame round the window and are screwed with
// 2 x M3 x 6 straight into the plastic (no heat-set inserts); nothing shows from outside. The window is smaller
// than the plate, so the plate face sits 3 mm (the wall) behind the outside and the jack nuts are protected.
// Parts: part = "plate" | "wall" (test piece of the rear wall) | "all" (both on one plate) | "assembly"
//
// Measurements (status):
//   MIDI: 5-pin DIN sockets (right-angle, PCB) on breakout boards 23 x 28 (Frank's, maker's picture)
//     board holes 18.5 apart, 7.1 from the rear edge (picture, 14.5 px/mm)                     – picture
//     board hole 2.2 (for M2)                                                                    – ESTIMATE
//     socket front 20 x 21, round opening centre 10.5 above the board                           – ESTIMATE, to measure
//   jack hole 6.2, nut 8 mm a/f        3.5 mm stereo panel jacks with M6 thread (AUDIO)       – ESTIMATE, type to confirm
//   panel thickness at the jacks 2.0   counterbore from inside                                 – ESTIMATE (jack thread length)
//   perfboard 60 x 40 (MIDI IN optocoupler circuit), holes 2.0 at 2.0 from the edges          – ESTIMATE
//   USB-C panel extensions, two (USB and UART), stacked: flange 24 x 10.2, 5 thick, body 35 – maker's picture
//     holes 3.2 (Frank), 13.4 between them (picture, Frank) -> 16.6 centre to centre; slotted +-0.6
//   wall 3.0                           as in mes_console.scad                                  – fixed

part = "assembly";

/* [Openings on the plate, x from the plate centre (code frame; labels are mirrored so they read from outside)] */
din_x = [-44, -20];              // MIDI IN, MIDI OUT
din_hole = 16.5;                 // DIN plug shell goes in
din_face = [20, 21]; din_cz = 10.5;   // socket front, centre of the opening above the board top
din_board = [23, 28]; din_bt = 1.6;
din_hole_pitch = 18.5; din_hole_back = 7.1; din_hole_d = 2.2;
jack_d = 6.2;
jack_x = [0, 13];                // AUDIO IN, AUDIO OUT
jack_y = 0;
jack_web = 2.0;                  // plate thickness left at each jack (counterbore from inside)
cb_d = 11;
usb_x = 40;
usb_y = [6.6, -6.6];             // USB (data) above, UART (flashing) below
usb_fl = [24, 10.2]; usb_fl_t = 5; usb_body = [14, 8, 30];
usb_pitch = 16.6; usb_hole = 3.4;  // M3 countersunk from outside, nuts behind the flange
usb_slot = 0.6;                  // slots take up the pitch tolerance
usb_open = [13.2, 8.2];          // the plug's grip goes in this far, up to the socket face

/* [Shelf behind the plate: DIN boards and perfboard lie on it] */
board = [60, 40];                // perfboard, x by depth
board_x = -22;
board_z0 = 35;                   // perfboard starts behind the DIN boards
hole_in = 2.0; hole_d = 2.0;
core_m2 = 1.6;                   // M2 screws cut their own thread
sh_t = 2.5;                      // shelf thickness
sh_x = [-57, 20];                // shelf from .. to
din_y = -(din_cz + din_bt);      // DIN board underside (y), opening centre at y = 0
sh_top = din_y - 2.5;            // shelf top: 2.5 mm ribs under the DIN boards
sh_len = board_z0 + board[1] + 2;
bd_stand = 3;                    // perfboard standoffs

/* [Plate, window, frame] */
t  = 3.0;                        // rear wall
PW = 116; PH = 34; pt = 3;        // plate (sits in a 3 mm recess of the frame)
ov = 5;                          // plate overlaps the window by this much all round
WW = PW - 2 * ov; WH = PH - 2 * ov;
gap = 0.3;
ear = 8; ear_t = 2.5; ear_h = 12;    // ears at both ends, on top of the frame
core_m3 = 2.6;                   // M3 cuts its own thread
fr = 3;                          // frame height = recess depth
lab = "Liberation Sans:style=Bold";
$fn = 40;

scr_x = PW / 2 + 3 + ear / 2;    // screw positions
FW = 2 * (PW / 2 + 3 + ear + 3); FH = PH + 2 * 4;   // frame outline

// plate: z = 0 is the outer face (against the inner face of the wall), +z goes into the console
module end_profile(g = 0)        // 45 degree end of the plate and its ear, in the x-z plane (right end)
  polygon([[PW / 2 - 1 + g, -0.01], [PW / 2 + g, -0.01], [PW / 2 + 3 + g, 3], [PW / 2 + 3 + ear, 3],
           [PW / 2 + 3 + ear, 3 + ear_t], [PW / 2 - 1 + g, 3 + ear_t]]);
module shelf() {
  translate([sh_x[0], sh_top - sh_t, pt - 0.01]) cube([sh_x[1] - sh_x[0], sh_t, sh_len]);
  for (x = [sh_x[0], sh_x[1] - 2.5]) hull() {                      // gussets at both ends
    translate([x, sh_top - 0.01, pt - 0.01]) cube([2.5, 0.01, sh_len]);
    translate([x, sh_top - 0.01, pt - 0.01]) cube([2.5, PH / 2 + sh_top - 1, 0.01]);
  }
  for (x = din_x, sx = [-1, 1])                                    // ribs under the DIN board holes
    translate([x + sx * din_hole_pitch / 2 - 3, sh_top - 0.01, pt + din_board[1] - din_hole_back - 4]) cube([6, din_y - sh_top + 0.01, 8]);
  for (sx = [-1, 1], sz = [0, 1])                                  // perfboard standoffs
    translate([board_x + sx * (board[0] / 2 - hole_in), sh_top - 0.01, pt + board_z0 + (sz ? board[1] - hole_in : hole_in)])
      rotate([-90, 0, 0]) cylinder(d = 5, h = bd_stand + 0.01);
}
module shelf_holes() {
  for (x = din_x, sx = [-1, 1])
    translate([x + sx * din_hole_pitch / 2, din_y + 0.1, pt + din_board[1] - din_hole_back]) rotate([90, 0, 0]) cylinder(d = core_m2, h = 7);
  for (sx = [-1, 1], sz = [0, 1])
    translate([board_x + sx * (board[0] / 2 - hole_in), sh_top + bd_stand + 0.1, pt + board_z0 + (sz ? board[1] - hole_in : hole_in)])
      rotate([90, 0, 0]) cylinder(d = core_m2, h = 7);
}
module plate() difference() {
  union() {
    translate([-PW / 2, -PH / 2, 0]) cube([PW, PH, pt]);
    for (m = [0, 1]) mirror([m, 0, 0]) translate([0, ear_h / 2, 0]) rotate([90, 0, 0]) linear_extrude(ear_h) end_profile();
    shelf();
  }
  shelf_holes();
  for (x = din_x) translate([x, 0, -1]) cylinder(d = din_hole, h = pt + 2);
  for (x = jack_x) {
    translate([x, jack_y, -1]) cylinder(d = jack_d, h = pt + 2);
    translate([x, jack_y, jack_web]) cylinder(d = cb_d, h = pt);
  }
  for (y = usb_y) {
    translate([usb_x, y, -1]) linear_extrude(pt + 2) offset(r = 1.5) square(usb_open - [3, 3], center = true);
    for (sx = [-1, 1]) translate([usb_x + sx * usb_pitch / 2, y, -1]) hull() for (dx = [-usb_slot, usb_slot]) translate([dx, 0, 0]) {
      cylinder(d = usb_hole, h = pt + 2);
      cylinder(d1 = 6.6, d2 = usb_hole, h = 1 + 1.6);       // countersink for M3 flat head
    }
  }
  for (sx = [-1, 1]) translate([sx * scr_x, 0, -1]) cylinder(d = 3.4, h = 10);
  // labels, 0.5 mm deep in the outer face, read from outside (outside looks along +z, so x is mirrored)
  translate([0, 0, -0.01]) linear_extrude(0.51) mirror([1, 0, 0]) {
    for (g = [[(din_x[0] + din_x[1]) / 2, "MIDI"], [(jack_x[0] + jack_x[1]) / 2, "AUDIO"]])
      translate([-g[0], 10.3]) text(g[1], size = 2.4, font = lab, halign = "center", valign = "center");
    for (i = [0 : 1]) translate([-din_x[i], -10.3]) text(i == 0 ? "IN" : "OUT", size = 2.2, font = lab, halign = "center", valign = "center");
    for (i = [0 : 1]) translate([-jack_x[i], -7.5]) text(i == 0 ? "IN" : "OUT", size = 2.2, font = lab, halign = "center", valign = "center");
    for (i = [0 : 1]) translate([-(usb_x - usb_fl[0] / 2 - 4.2), usb_y[i]]) text(i == 0 ? "USB" : "UART", size = 1.9, font = lab, halign = "center", valign = "center");
  }
}

// rear wall test piece: z = -t .. 0 the wall (outer face at -t), frame on its inner face
module wall() difference() {
  union() {
    translate([-FW / 2 - 6, -FH / 2 - 6, -t]) cube([FW + 12, FH + 12, t]);
    translate([-FW / 2, -FH / 2, 0]) cube([FW, FH, fr]);
  }
  translate([-WW / 2, -WH / 2, -t - 1]) cube([WW, WH, t + 2]);                                   // window
  translate([-(PW + 2 * gap) / 2, -(PH + 2 * gap) / 2, -0.01]) cube([PW + 2 * gap, PH + 2 * gap, fr + 1]);   // recess
  for (m = [0, 1]) mirror([m, 0, 0]) translate([0, ear_h / 2 + gap, 0]) rotate([90, 0, 0]) linear_extrude(ear_h + 2 * gap)
    polygon([[PW / 2 - 1, -0.01], [PW / 2 + gap, -0.01], [PW / 2 + 3 + gap, 3], [PW / 2 + 3 + gap, 3.01], [PW / 2 - 1, 3.01]]);
  for (sx = [-1, 1]) translate([sx * scr_x, 0, -t + 1]) cylinder(d = core_m3, h = t + fr);   // 1 mm skin outside
}

module mockups() {
  color([0.1, 0.1, 0.12]) for (x = din_x) {
    translate([x - din_board[0] / 2, din_y, pt]) cube([din_board[0], din_bt, din_board[1]]);
    translate([x - din_face[0] / 2, din_y + din_bt, pt]) difference() { cube([din_face[0], din_face[1], 20]); translate([din_face[0] / 2, din_cz, -1]) cylinder(d = 15, h = 9); }
  }
  color([0.1, 0.45, 0.2]) translate([board_x - board[0] / 2, sh_top + bd_stand, pt + board_z0]) cube([board[0], 1.6, board[1]]);
  color([0.1, 0.1, 0.1]) for (y = usb_y) translate([usb_x, y, pt]) {
    translate([-usb_fl[0] / 2, -usb_fl[1] / 2, 0]) cube([usb_fl[0], usb_fl[1], usb_fl_t]);
    translate([-usb_body[0] / 2, -usb_body[1] / 2, usb_fl_t]) cube(usb_body);
  }
  color("silver") for (x = jack_x) translate([x, jack_y, pt]) cylinder(d = 9, h = 9.5);
}

module plate_print() plate();                                        // outer face on the bed
module wall_print() translate([0, 0, t]) wall();                     // outer face on the bed

if (part == "plate") plate_print();
else if (part == "wall") wall_print();
else if (part == "all") { plate_print(); translate([0, FH + 20, 0]) wall_print(); }
else if (part == "plate_in_place") plate();
else if (part == "wall_in_place") wall();
else if (part == "mockups") mockups();
else {
  color([0.2, 0.2, 0.22]) wall();
  color([0.35, 0.35, 0.38]) plate();
  mockups();
}
