// Connector plate for the MES pro console (mes_console.scad) – DoeKlong. DRAFT, measurements still to confirm.
// A separate plate for MIDI IN/OUT, AUDIO IN/OUT and USB that goes into a window in the rear wall from inside.
// The jacks are soldered to a perfboard that is screwed to four posts on the back of the plate, so plate, jacks
// and board come out as one unit. Two ears at the ends lie on a frame round the window and are screwed with
// 2 x M3 x 6 straight into the plastic (no heat-set inserts); nothing shows from outside. The window is smaller
// than the plate, so the plate face sits 3 mm (the wall) behind the outside and the jack nuts are protected.
// Parts: part = "plate" | "wall" (test piece of the rear wall) | "all" (both on one plate) | "assembly"
//
// Measurements (status):
//   jack hole 6.2, nut 8 mm a/f        3.5 mm stereo panel jacks with M6 thread        – ESTIMATE, type to confirm
//   panel thickness at the jacks 2.0   counterbore from inside                          – ESTIMATE (jack thread length)
//   jack body behind the panel 9.5     = height of the board posts                      – ESTIMATE
//   perfboard 70 x 30, holes 2.0 at 2.0 from the edges                                  – ESTIMATE (Frank's set: 3 x 7 cm)
//   USB-C panel extension (Frank's): flange 24 x 10.2, 5 thick, body 35 long          – maker's picture
//     holes 3.2 (Frank), 13.4 between them (picture, Frank) -> 16.6 centre to centre; slotted +-0.6
//     plug grip of the cable that goes in: up to 12.6 x 7.6                           – ESTIMATE
//   wall 3.0                           as in mes_console.scad                           – fixed

part = "assembly";

/* [Jacks and USB on the plate, x from the plate centre as seen from outside] */
jack_d = 6.2;
jack_x = [-42, -29, -13, 0];     // MIDI IN, MIDI OUT, AUDIO IN, AUDIO OUT
jack_y = 0;
jack_web = 2.0;                  // plate thickness left at each jack (counterbore from inside)
cb_d = 11;
show_usb = true;
usb_x = 36;                      // beside the perfboard: the socket body (35 mm) goes past it
usb_fl = [24, 10.2]; usb_fl_t = 5; usb_body = [14, 8, 30];
usb_pitch = 16.6; usb_hole = 3.4;  // M3 countersunk from outside, nuts behind the flange
usb_slot = 0.6;                  // slots take up the pitch tolerance
usb_open = [13.2, 8.2];          // the plug's grip goes in this far, up to the socket face

/* [Perfboard] */
board = [70, 30];
board_x = -19;                   // board centre (under the four jacks)
hole_in = 2.0; hole_d = 2.0;
post_h = 9.5;                    // jack body behind the panel
post_d = 5; core_m2 = 1.6;       // M2 screw cuts its own thread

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
module plate() difference() {
  union() {
    translate([-PW / 2, -PH / 2, 0]) cube([PW, PH, pt]);
    for (m = [0, 1]) mirror([m, 0, 0]) translate([0, ear_h / 2, 0]) rotate([90, 0, 0]) linear_extrude(ear_h) end_profile();
    for (sx = [-1, 1], sy = [-1, 1])
      translate([board_x + sx * (board[0] / 2 - hole_in), sy * (board[1] / 2 - hole_in), pt - 0.01]) cylinder(d = post_d, h = post_h + 0.01);
  }
  for (x = jack_x) {
    translate([x, jack_y, -1]) cylinder(d = jack_d, h = pt + 2);
    translate([x, jack_y, jack_web]) cylinder(d = cb_d, h = pt);
  }
  if (show_usb) {
    translate([usb_x, jack_y, -1]) linear_extrude(pt + 2) offset(r = 1.5) square(usb_open - [3, 3], center = true);
    for (sx = [-1, 1]) translate([usb_x + sx * usb_pitch / 2, jack_y, -1]) hull() for (dx = [-usb_slot, usb_slot]) translate([dx, 0, 0]) {
      cylinder(d = usb_hole, h = pt + 2);
      cylinder(d1 = 6.6, d2 = usb_hole, h = 1 + 1.6);       // countersink for M3 flat head
    }
  }
  for (sx = [-1, 1]) translate([sx * scr_x, 0, -1]) cylinder(d = 3.4, h = 10);
  for (sx = [-1, 1], sy = [-1, 1])
    translate([board_x + sx * (board[0] / 2 - hole_in), sy * (board[1] / 2 - hole_in), pt + post_h - 5]) cylinder(d = core_m2, h = 6);
  // labels, 0.5 mm deep in the outer face, read from outside (outside looks along +z, so x is mirrored)
  translate([0, 0, -0.01]) linear_extrude(0.51) mirror([1, 0, 0]) {
    for (g = [[(jack_x[0] + jack_x[1]) / 2, "MIDI"], [(jack_x[2] + jack_x[3]) / 2, "AUDIO"]])
      translate([-g[0], 7.5]) text(g[1], size = 2.6, font = lab, halign = "center", valign = "center");
    for (i = [0 : 3]) translate([-jack_x[i], -7.5]) text(i % 2 == 0 ? "IN" : "OUT", size = 2.2, font = lab, halign = "center", valign = "center");
    if (show_usb) translate([-usb_x, -7.5]) text("USB", size = 2.2, font = lab, halign = "center", valign = "center");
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

module plate_print() plate();                                        // outer face on the bed
module wall_print() translate([0, 0, t]) wall();                     // outer face on the bed

if (part == "plate") plate_print();
else if (part == "wall") wall_print();
else if (part == "all") { plate_print(); translate([0, FH + 20, 0]) wall_print(); }
else if (part == "plate_in_place") plate();
else if (part == "wall_in_place") wall();
else if (part == "mockups") {
  translate([board_x - board[0] / 2, -board[1] / 2, pt + post_h]) cube([board[0], board[1], 1.6]);
  if (show_usb) translate([usb_x, jack_y, pt]) {
    translate([-usb_fl[0] / 2, -usb_fl[1] / 2, 0]) cube([usb_fl[0], usb_fl[1], usb_fl_t]);
    translate([-usb_body[0] / 2, -usb_body[1] / 2, usb_fl_t]) cube(usb_body);
  }
  for (x = jack_x) translate([x, jack_y, pt]) cylinder(d = 9, h = post_h);
}
else {
  color([0.2, 0.2, 0.22]) wall();
  color([0.35, 0.35, 0.38]) plate();
  color([0.1, 0.45, 0.2]) translate([board_x - board[0] / 2, -board[1] / 2, pt + post_h]) cube([board[0], board[1], 1.6]);
  if (show_usb) color([0.1, 0.1, 0.1]) translate([usb_x, jack_y, pt]) {
    translate([-usb_fl[0] / 2, -usb_fl[1] / 2, 0]) cube([usb_fl[0], usb_fl[1], usb_fl_t]);
    translate([-usb_body[0] / 2, -usb_body[1] / 2, usb_fl_t]) cube(usb_body);
  }
  for (x = jack_x) color("silver") translate([x, jack_y, pt]) cylinder(d = 9, h = post_h);
}
