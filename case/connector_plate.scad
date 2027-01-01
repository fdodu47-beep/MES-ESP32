// Connector plate (IO module) for the MES pro console (mes_console.scad) – DoeKlong. DRAFT, measurements still to confirm.
// A separate plate for MIDI IN/OUT, AUDIO IN/OUT and USB that goes into a window in the rear wall from inside.
// The jacks are soldered to a perfboard that is screwed to four posts on the back of the plate, so plate, jacks
// and board come out as one unit. Two ears at the ends lie on a frame round the window and are screwed with
// 2 x M3 x 6 straight into the plastic (no heat-set inserts); nothing shows from outside. The window is smaller
// than the plate, so the plate face sits 3 mm (the wall) behind the outside and the jack nuts are protected.
// Parts: part = "plate" | "plate_white" (label inlay) | "bars" | "wall" (test piece of the rear wall) | "all" | "assembly"
//
// Measurements (status):
//   MIDI: 5-pin DIN sockets (right-angle, PCB) on breakout boards 23 x 28 (Frank's, maker's picture)
//     board holes 18.5 apart, 7.1 from the rear edge (picture, 14.5 px/mm)                     – picture
//     board hole 2.2 (for M2)                                                                    – ESTIMATE
//     socket front 20 x 21, round opening centre 10.5 above the board                           – ESTIMATE, to measure
//   AUDIO OUT: PCM5102 module 32 x 17 (picture), 3.5 mm jack on the short end, no mounting holes
//     jack barrel 5.0, axis 2.6 above the board, jack front 1.0 beyond the board edge         – ESTIMATE, to measure
//     held in a pocket (its rear end takes the plug force) + a screwed bar over the rear corners; wires soldered from the top, no pin headers
//   AUDIO IN: TRRS breakout (jack on the board), board 14 x 17, jack as above                    – ESTIMATE, to measure
//     the PCM1808 module (34 x 27.2) goes elsewhere in the console, wired to this jack
//   perfboard 60 x 40 (MIDI circuit), holes 2.0 at 2.4 from the edges (similar board, picture) – Frank's board to measure
//   USB-C panel extensions, three (USB and UART stacked, HOST upright): flange 24 x 10.2, 5 thick, body 35 – maker's picture
//     screwed from inside with 2 x M3 x 8 each into blind core holes (flange thickness 5 ESTIMATE: measure before printing)
//     holes 3.2 (Frank), 13.4 between them (picture, Frank) -> 16.6 centre to centre; slotted +-0.6
//   wall 3.0                           as in mes_console.scad                                  – fixed

include <io_interface.scad>

part = "assembly";

/* [Openings on the plate, x from the plate centre (code frame; labels are mirrored so they read from outside)] */
din_x = [-56, -23];              // MIDI IN, MIDI OUT
din_hole = 16.5;                 // DIN plug shell goes in
din_face = [20, 21]; din_cz = 10.5;   // socket front, centre of the opening above the board top
din_board = [23, 28]; din_bt = 1.6;
din_hole_pitch = 18.5; din_hole_back = 7.1; din_hole_d = 2.2;
// jack modules: [x, board width, board depth, axis above the board top, jack front beyond the board edge, barrel d]
mods = [[-1.5, 14, 17, 2.6, 1.0, 5.0],    // AUDIO IN: TRRS breakout (ESTIMATE, to measure)
        [16, 17, 32, 2.6, 1.0, 5.0]];   // AUDIO OUT: PCM5102 module 32 x 17 (picture; jack ESTIMATE)
mod_bt = 1.6;
jack_y = -4;                     // jack axis height (lowered 4 mm: room for the power switch above the boards)
function mod_y(m) = jack_y - (m[3] + mod_bt);   // module underside
usb_x = 40;
usb_y = [6.6, -6.6];             // USB (data) above, UART (flashing) below
usb_fl = [24, 10.2]; usb_fl_t = 5; usb_body = [14, 8, 30];
usb_pitch = 16.6;                // flange holes 3.2 (Frank), 13.4 between them
// screwed from inside (Frank 31.12.): 2 x M3 x 8 through each flange into blind 2.6 core holes; nothing shows outside.
// A 1.5 mm pad behind the plate gives the screws 4 mm of thread (0.5 mm skin left on the outer face).
usb_pad = 1.5; usb_skin = 0.5;
usb_open = [13.2, 8.2];          // the plug's grip goes in this far, up to the socket face
// power switch: miniature toggle (MTS-102 type, 1 pole, 3 A), bushing M6, body 13 x 8, 10 deep + 5 lugs – ESTIMATE
// wired into VBUS of the USB extension (the UART port also powers the board: then the switch does not cut it)
sw_pos = [23.5, 3];
sw_hole = 6.2; sw_body = [8, 13, 15];
// third USB-C panel extension (same type), upright: HOST for USB devices such as a DC-coupled CV interface in the
// rack; its plug goes into a USB-C breakout on the perfboard (second USB port of the P4, full speed, own 5 V + fuse)
host_x = 62;
/* [Labels: inlaid white, 0.6 deep in the outer face (printed face down, so they lie in the first layers)] */
lab_inlay = 0.6;
lab_big = 3.4; lab_small = 3.0; lab_usb = 2.6;

/* [Shelf behind the plate: DIN boards and perfboard lie on it] */
board = [60, 40];                // perfboard, x by depth
board_x = -32;
board_z0 = 42;                   // perfboard starts behind the DIN boards
hole_in = 2.4; hole_d = 2.0;     // 55.2 x 35.2 centre to centre (like Adafruit 4785); drill to 2.2 for M2
// keep ~25 mm free above the perfboard (Dupont plugs stand upright), parts on it at most 12 mm
core_m2 = 1.6;                   // M2 screws cut their own thread: M2 x 6 for the DIN boards and the perfboard
sh_t = 2.5;                      // shelf thickness
sh_x = [-69, 27];                // shelf from .. to
din_y = -(din_cz + din_bt);      // DIN board underside (y), opening centre at y = 0
sh_top = din_y - 2.5;            // shelf top: 2.5 mm ribs under the DIN boards
sh_len = board_z0 + board[1] + 2;
bd_stand = 3;                    // perfboard standoffs
// two feet under the rear end of the shelf: M3 x 8 from below through the case floor into them, so plugging in
// (which pushes the plate inwards, away from the wall) is taken by the floor and not only by the two ear screws
foot_d = 8;
foot_h = (sh_top - sh_t) - (if_floor_y + 0.2);    // from the shelf underside down to 0.2 above the floor
function cp_feet() = if_feet;                     // [x, z] in the plate frame (io_interface.scad)
function cp_foot_y() = if_floor_y + 0.2;          // underside of the feet

/* [Plate, window, frame] */
t  = 3.0;                        // rear wall
// plate outline, window, frame, ears and feet: io_interface.scad (shared with the console, keep it unchanged)
pt = if_fr;                      // plate thickness = recess depth
ov = if_ov; gap = if_gap; fr = if_fr;
WW = PW - 2 * ov; WH = PH - 2 * ov;
ear = if_ear; ear_t = if_ear_t; ear_h = if_ear_h;
core_m3 = 2.6;                   // M3 cuts its own thread
lab = "Liberation Sans:style=Bold";
$fn = 40;

scr_x = if_scr_x;                // screw positions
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
  for (m = mods) translate([m[0] - m[1] / 2 - 2, sh_top - 0.01, pt - 0.01]) difference() {   // pockets for the jack modules
    cube([m[1] + 4, mod_y(m) - sh_top + mod_bt, m[4] + m[2] + 4]);                  // rear end takes the plug force
    translate([2 - 0.2, mod_y(m) - sh_top, -1]) cube([m[1] + 0.4, 5, m[4] + m[2] + 0.3 + 1]);   // board seat + side guides
    translate([4, -1, -1]) cube([m[1] - 4, mod_y(m) - sh_top + 0.5, m[4] + m[2] - 3]);          // room under the board
  }
  for (f = cp_feet()) translate([f[0], cp_foot_y(), f[1]]) rotate([-90, 0, 0]) cylinder(d = foot_d, h = foot_h + 0.01);
  for (sx = [-1, 1], sz = [0, 1])                                  // perfboard standoffs
    translate([board_x + sx * (board[0] / 2 - hole_in), sh_top - 0.01, pt + board_z0 + (sz ? board[1] - hole_in : hole_in)])
      rotate([-90, 0, 0]) cylinder(d = 5, h = bd_stand + 0.01);
}
module shelf_holes() {
  for (f = cp_feet()) translate([f[0], cp_foot_y() - 0.01, f[1]]) rotate([-90, 0, 0]) cylinder(d = core_m3, h = foot_h + sh_t - 0.3);
  for (m = mods, sx = [-1, 1]) translate([m[0] + sx * (m[1] / 2 - 1.5), mod_y(m) + 1.3, pt + m[4] + m[2] + 2.15]) rotate([90, 0, 0]) cylinder(d = core_m2, h = 7);
  for (x = din_x, sx = [-1, 1])
    translate([x + sx * din_hole_pitch / 2, din_y + 0.1, pt + din_board[1] - din_hole_back]) rotate([90, 0, 0]) cylinder(d = core_m2, h = 7);
  for (sx = [-1, 1], sz = [0, 1])
    translate([board_x + sx * (board[0] / 2 - hole_in), sh_top + bd_stand + 0.1, pt + board_z0 + (sz ? board[1] - hole_in : hole_in)])
      rotate([90, 0, 0]) cylinder(d = core_m2, h = 7);
}
// bar on each pocket's rear end (flush with the board top); two tabs reach 1.8 mm over the board's rear corners
// (the pin row between them stays free) and hold it down; 2 x M2 x 8. The pocket's rear end takes the plug force.
module mod_bar(m) difference() {
  union() {
    translate([0, 0.3, 0]) cube([m[1] + 4, 4, 2.5]);
    for (x = [0, m[1]]) translate([x, -1.8, 0]) cube([4, 2.2, 2.5]);
  }
  for (sx = [-1, 1]) translate([(m[1] + 4) / 2 + sx * (m[1] / 2 - 1.5), 2.15, -3]) cylinder(d = 2.4, h = 10);
}
module bars() for (i = [0 : len(mods) - 1]) translate([i * 30, 0, 0]) mod_bar(mods[i]);
module bars_in_place() for (m = mods) translate([m[0] - m[1] / 2 - 2, mod_y(m) + mod_bt + 0.01, pt + m[4] + m[2]]) multmatrix([[1,0,0,0],[0,0,1,0],[0,1,0,0]]) mod_bar(m);
module plate() difference() {
  union() {
    translate([-PW / 2, -PH / 2, 0]) cube([PW, PH, pt]);
    for (m = [0, 1]) mirror([m, 0, 0]) translate([0, ear_h / 2, 0]) rotate([90, 0, 0]) linear_extrude(ear_h) end_profile();
    shelf();
    translate([usb_x, 0, pt - 0.01]) linear_extrude(usb_pad + 0.01) square([usb_fl[0], 2 * usb_y[0] + usb_fl[1]], center = true);   // as big as the flanges: clear of the switch
    translate([host_x, 0, pt - 0.01]) linear_extrude(usb_pad + 0.01) square([usb_fl[1], usb_fl[0]], center = true);
  }
  shelf_holes();
  for (x = din_x) translate([x, 0, -1]) cylinder(d = din_hole, h = pt + 2);
  for (m = mods) translate([m[0], jack_y, -1]) cylinder(d = m[5] + 1.2, h = pt + 2);
  translate([sw_pos[0], sw_pos[1], -1]) cylinder(d = sw_hole, h = pt + 2);
  for (q = [[host_x, 0, 90], [usb_x, usb_y[0], 0], [usb_x, usb_y[1], 0]]) translate([q[0], q[1], 0]) rotate([0, 0, q[2]]) {
    translate([0, 0, -1]) linear_extrude(pt + usb_pad + 2) offset(r = 1.5) square(usb_open - [3, 3], center = true);
    for (sx = [-1, 1]) translate([sx * usb_pitch / 2, 0, usb_skin]) cylinder(d = core_m3, h = pt + usb_pad);
  }
  for (sx = [-1, 1]) translate([sx * scr_x, 0, -1]) cylinder(d = 3.4, h = 10);
  translate([0, 0, -0.01]) linear_extrude(lab_inlay + 0.01) labels();
}
// labels, read from outside (outside looks along +z, so x is mirrored); the window shows y within +-(PH / 2 - ov)
module tri(up) polygon(up ? [[-1.1, -0.9], [1.1, -0.9], [0, 1.0]] : [[-1.1, 0.9], [1.1, 0.9], [0, -1.0]]);
module labels() mirror([1, 0, 0]) {
  translate([-(din_x[0] + din_x[1]) / 2, 10.9]) text("MIDI", size = lab_big, font = lab, halign = "center", valign = "center");
  for (i = [0 : 1]) translate([-din_x[i], -10.9]) text(i == 0 ? "IN" : "OUT", size = lab_small, font = lab, halign = "center", valign = "center");
  translate([-(mods[0][0] + mods[1][0]) / 2, 4.2]) text("AUDIO", size = lab_big, font = lab, halign = "center", valign = "center");
  for (g = [[mods[0][0], "IN"], [mods[1][0], "OUT"]]) translate([-g[0], jack_y - 6.9]) text(g[1], size = lab_small, font = lab, halign = "center", valign = "center");
  // power switch: I above (on), O below (off)
  translate([-sw_pos[0], sw_pos[1] + 7.6]) text("I", size = lab_small, font = lab, halign = "center", valign = "center");
  translate([-sw_pos[0], sw_pos[1] - 7.6]) text("O", size = lab_small, font = lab, halign = "center", valign = "center");
  // USB above, UART below: in the band between the two openings, with arrows
  translate([-(usb_x + 5.2), 0]) { text("USB", size = lab_usb, font = lab, halign = "center", valign = "center"); translate([-4.6, 0]) tri(true); }
  translate([-(usb_x - 5.2), 0]) { text("UART", size = lab_usb, font = lab, halign = "center", valign = "center"); translate([5.4, 0]) tri(false); }
  translate([-(host_x - 7.6), 0]) rotate([0, 0, 90]) text("HOST", size = lab_usb, font = lab, halign = "center", valign = "center");
}
module plate_white() translate([0, 0, 0]) linear_extrude(lab_inlay) labels();

// rear wall test piece: z = -t .. 0 the wall (outer face at -t), frame on its inner face
// frame_add / window_cut are also used by mes_console.scad
function cp_frame() = [FW, FH];
module frame_add() translate([-FW / 2, -FH / 2, 0]) cube([FW, FH, fr]);
module wall() difference() {
  union() {
    translate([-FW / 2 - 6, -FH / 2 - 6, -t]) cube([FW + 12, FH + 12, t]);
    frame_add();
  }
  window_cut();
}
module window_cut() {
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
  color([0.1, 0.1, 0.1]) for (y = usb_y) translate([usb_x, y, pt + usb_pad]) {
    translate([-usb_fl[0] / 2, -usb_fl[1] / 2, 0]) cube([usb_fl[0], usb_fl[1], usb_fl_t]);
    translate([-usb_body[0] / 2, -usb_body[1] / 2, usb_fl_t]) cube(usb_body);
  }
  for (m = mods) {
    color([0.6, 0.12, 0.3]) translate([m[0] - m[1] / 2, mod_y(m), pt + m[4]]) cube([m[1], mod_bt, m[2]]);
    color([0.1, 0.1, 0.1]) translate([m[0] - 3, mod_y(m) + mod_bt, pt]) cube([6, 5, 12]);
  }
  color([0.1, 0.1, 0.1]) translate([host_x, 0, pt + usb_pad]) rotate([0, 0, 90]) {
    translate([-usb_fl[0] / 2, -usb_fl[1] / 2, 0]) cube([usb_fl[0], usb_fl[1], usb_fl_t]);
    translate([-usb_body[0] / 2, -usb_body[1] / 2, usb_fl_t]) cube(usb_body);
  }
  color([0.75, 0.75, 0.78]) translate([sw_pos[0] - sw_body[0] / 2, sw_pos[1] - sw_body[1] / 2, pt]) cube(sw_body);
  color([0.75, 0.75, 0.78]) translate([sw_pos[0], sw_pos[1], -9]) cylinder(d = 6, h = 9);
}

module plate_print() plate();                                        // outer face on the bed
module wall_print() translate([0, 0, t]) wall();                     // outer face on the bed

if (part == "plate") plate_print();
else if (part == "plate_white") plate_white();
else if (part == "plate_white_in_place") plate_white();
else if (part == "wall") wall_print();
else if (part == "all") { plate_print(); translate([0, FH + 20, 0]) wall_print(); translate([70, 0, 0]) bars(); }
else if (part == "plate_in_place") plate();
else if (part == "wall_in_place") wall();
else if (part == "mockups") mockups();
else if (part == "bars") bars();
else if (part == "bars_in_place") bars_in_place();
else if (part == "none") { }
else {
  color([0.2, 0.2, 0.22]) wall();
  color([0.35, 0.35, 0.38]) plate();
  color([0.35, 0.35, 0.38]) bars_in_place();
  mockups();
}
