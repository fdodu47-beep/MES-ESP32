// MES pro – flat minimal case for the Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3 – DoeKlong
// A front frame holds the cover glass by its edge. The board (glass first) drops into the frame from the back with
// nothing in the way. The flat lid is screwed to the four threaded standoffs that are already on the board (M2.5 x 8 from
// the back). Four blocks under the lid drop into the corners of the frame; four M2.5 x 6 pan head screws through the short side walls
// into these blocks hold the frame on the lid, so the frame cannot come off the front. Glass, board, lid and frame are one block.
// Openings: 2 x USB-C (side), TF card and three holes for RESET / BOOT / POWER (top, press with a paper clip),
// 40-pin header in the lid (for the ribbon cable), microphones, vent slots over the P4 module.
// Labels "USB", "UART", "SD", "RST", "BOOT", "PWR" are white inlays in the front of the frame (first layers).
// Colours: black frame and lid, white labels, lettering and logo square, orange logo bar (inlays 0.6 mm deep).
// Parts: part = "frame" (black) | "frame_white" | "lid" (black) | "lid_white" | "lid_orange" |
//               "all" (black: frame + lid) | "all_white" | "all_orange" | "assembly"
// "all*" are in print orientation (frame front face down, lid outer face down) and share one origin.
//
// Coordinates follow the board drawing seen from the BACK: x from the board edge with the USB-C ports,
// y from the edge with the 40-pin header; z = 0 is the front face of the case.
// Board data: Waveshare outline drawing (PCB 102.5 x 60, glass 114.4 x 66.8). Measured on the real board: stack 7.1, standoffs 3.8 mm, M2.5.

part = "assembly";

/* [Board] */
pcb_l = 102.5;  pcb_w = 60;  pcb_t = 1.6;
glass_l = 114.4; glass_w = 66.8;
glass_x0 = -3.6;          // glass edge beyond the USB side of the board (drawing: about 3.0 to 4.2)
glass_y0 = -3.4;          // glass centred across the board
stack  = 7.1;             // front of the glass to the back (component side) of the board (measured)
so_h   = 3.8;             // height of the threaded standoffs on the back of the board (measured, M2.5)
clear  = 5.5;             // free height above the board under the lid (USB-C, connectors, inductors)
holes  = [[5.25, 5], [96.9, 5], [5.25, 55], [96.9, 55]];   // board mounting holes = standoffs

/* [Case] */
t   = 2.4;    // wall
lip = 1.2;    // front frame in front of the glass
over = 1.5;   // frame covers the glass edge (the display starts ~4.9 mm inside the glass)
c   = 0.6;    // clearance around the glass
lid = 2.0;    // lid thickness
R   = 3;      // outer corner radius
wall_gap = 0.15; // walls this much lower than the lid: the lid always rests on the standoffs, never on the walls

/* [Screws into the standoffs] */
scr_d = 2.9;  csk_d = 5.4;   // M2.5 countersunk (ISO 10642), M2.5 x 8 (lid + spacer + ~4 mm in the standoff); for M3: 3.4 / 6.4

include <doeklong_logo.scad>

$fn = 48;
px0 = glass_x0 - c;  px1 = glass_x0 + glass_l + c;      // pocket (inner size)
py0 = glass_y0 - c;  py1 = glass_y0 + glass_w + c;
ox0 = px0 - t; ox1 = px1 + t; oy0 = py0 - t; oy1 = py1 + t;
z_pcb = lip + stack;              // back of the board
spacer = max(0, clear - so_h);   // spacers on the lid that stand on the standoffs
z_so  = z_pcb + so_h + spacer;    // underside of the lid
z_l   = z_so - wall_gap;          // top of the walls
H     = z_so + lid;               // total height (lid in place)

module rbox(x0, y0, x1, y1, r) translate([x0, y0]) offset(r = r) offset(delta = -r) square([x1 - x0, y1 - y0]);

// openings
usb_y = [21.4, 38.6];  usb_w = 12.5; usb_h = 7.0;   // USB-C plug overmold
tf_x = 50.5;  tf_w = 17;                            // TF card (push-push), top edge (y = pcb_w)
btn_x = [pcb_l - 23 - 2*8.35, pcb_l - 23 - 8.35, pcb_l - 23];   // RESET, BOOT, POWER (side buttons, top edge)
btn_z = z_pcb + 1.5;
btn_d = 2.6;
mics = [[11.2, 2.2], [11.2, 57.8]];
hdr_c = [58.67, 3.75]; hdr_open = [58, 10];          // 2 x 20 header, room for the ribbon plug
vent_x = [52, 56, 60, 64, 68]; vent_y = [22, 38];


// display window edges (front)
wx0 = glass_x0 + over; wx1 = glass_x0 + glass_l - over;
wy0 = glass_y0 + over; wy1 = glass_y0 + glass_w - over;

module frame() difference() {
  difference() {
    linear_extrude(z_l) rbox(ox0, oy0, ox1, oy1, R);
    translate([0, 0, lip]) linear_extrude(z_l) rbox(px0, py0, px1, py1, 0.8);
  }
  // display window with a chamfer at the front
  hull() {
    translate([0, 0, -0.01]) linear_extrude(0.01) rbox(wx0 - 1, wy0 - 1, wx1 + 1, wy1 + 1, 2);
    translate([0, 0, lip - 0.2]) linear_extrude(0.4) rbox(wx0, wy0, wx1, wy1, 1);
  }
  // USB-C, side wall at x = px0
  // (open to the top, the lid closes them)
  for (y = usb_y) hull() {
    for (s = [-1, 1]) translate([ox0 - 1, y + s * (usb_w/2 - 2), z_pcb + 1.65 - usb_h/2 + 2]) rotate([0, 90, 0]) cylinder(r = 2, h = t + 2);
    translate([ox0 - 1, y - usb_w/2, z_l]) cube([t + 2, usb_w, 1]);
  }
  // side screws into the lid's corner blocks (countersunk outside)
  for (b = blk_c) translate([b[2] ? ox1 + 0.01 : ox0 - 0.01, b[1], side_z]) rotate([0, b[2] ? -90 : 90, 0])
    cylinder(d = side_d, h = t + 1);
  // TF card, top wall
  translate([tf_x - tf_w/2, py1 - 1, z_pcb - 0.4]) cube([tf_w, t + 2, 3.4]);
  // button holes with a funnel outside (paper clip)
  for (x = btn_x) translate([x, oy1 + 0.01, btn_z]) rotate([90, 0, 0]) {
    cylinder(d = btn_d, h = t + 2);
    cylinder(d1 = btn_d + 2, d2 = btn_d, h = 1);
  }
  translate([0, 0, -0.01]) linear_extrude(inlay + 0.01) front_art();
}

inlay = 0.6;
lab = "Liberation Sans:style=Bold";

// labels in the front face of the frame, seen from the front: buttons and TF along the top edge, USB on the right
module front_art() mirror([1, 0, 0]) {
  ym = (wy1 + oy1) / 2;            // middle of the top border
  for (i = [0 : 2]) translate([-btn_x[i], ym]) text(["RST", "BOOT", "PWR"][i], size = 2.0, font = lab, halign = "center", valign = "center");
  translate([-tf_x, ym]) text("SD", size = 2.2, font = lab, halign = "center", valign = "center");
  xm = -(ox0 + wx0) / 2;           // middle of the border on the USB side
  for (i = [0 : 1]) translate([xm, usb_y[i]]) rotate(90)
    text(["USB", "UART"][i], size = 2.2, font = lab, halign = "center", valign = "center");
}
module frame_inlay() linear_extrude(inlay) front_art();

// 2D artwork on the outside of the lid as seen from the back, c = "white" | "orange" | "both"
module lid_art(c = "both") {
  if (c != "orange") {
    translate([6, 46]) doeklong_logo_light(62);
    translate([24, 25]) text("MES pro", size = 7, font = lab, halign = "center");
  }
  if (c != "white") translate([6, 46]) doeklong_logo_accent(62);
}

// lid in assembly position (z_so .. H). Corner blocks drop into the frame and take the side screws.
cl = 0.3; blk = 6; blk_h = 4;
blk_c = [for (sx = [0, 1], sy = [0, 1]) [sx ? px1 - cl - blk/2 : px0 + cl + blk/2, sy ? py1 - cl - blk/2 : py0 + cl + blk/2, sx]];
side_d = 2.9;                    // M2.5 x 6 pan or cheese head through the wall
side_hole = 2.2;                 // core hole in the block (screw cuts its thread in PETG)
side_z = z_so - blk_h/2;
module lid_body() difference() {
  union() {
    translate([0, 0, z_so]) linear_extrude(lid) rbox(ox0, oy0, ox1, oy1, R);
    for (b = blk_c) translate([b[0] - blk/2, b[1] - blk/2, z_so - blk_h]) cube([blk, blk, blk_h + 0.01]);
    for (h = holes) translate([h[0], h[1], z_so - spacer]) cylinder(d = 5.5, h = spacer + 0.01);
  }
  for (b = blk_c) translate([b[2] ? px1 + 1 : px0 - 1, b[1], side_z]) rotate([0, b[2] ? -90 : 90, 0]) cylinder(d = side_hole, h = blk + 1);
  for (h = holes) translate([h[0], h[1], z_so - spacer - 1]) cylinder(d = scr_d, h = spacer + 1.1);
  for (h = holes) translate([h[0], h[1], z_so - 1]) {
    cylinder(d = scr_d, h = lid + 2);
    translate([0, 0, 1 + lid - (csk_d - scr_d)/2]) cylinder(d1 = scr_d, d2 = csk_d, h = (csk_d - scr_d)/2 + 0.01);
    translate([0, 0, 1 + lid]) cylinder(d = csk_d, h = 1);
  }
  translate([hdr_c[0], hdr_c[1], z_so - 1]) linear_extrude(lid + 2)
    offset(r = 1) offset(delta = -1) square(hdr_open, center = true);
  for (m = mics) translate([m[0], m[1], z_so - 1]) cylinder(d = 1.6, h = lid + 2);
  for (x = vent_x) translate([x, 0, z_so - 1]) linear_extrude(lid + 2)
    hull() { translate([0, vent_y[0]]) circle(d = 1.8); translate([0, vent_y[1]]) circle(d = 1.8); }
  translate([0, 0, H - inlay]) linear_extrude(inlay + 1) lid_art("both");
}
module lid_inlay(cc) translate([0, 0, H - inlay]) linear_extrude(inlay) lid_art(cc);

// print orientation: lid flipped (outer face on the bed), placed beside the frame
dy = oy1 - oy0 + 8;
module flip() translate([0, oy1 + dy + oy0, H]) rotate([180, 0, 0]) children();

if (part == "frame") frame();
else if (part == "frame_white") frame_inlay();
else if (part == "lid") flip() lid_body();
else if (part == "lid_white") flip() lid_inlay("white");
else if (part == "lid_orange") flip() lid_inlay("orange");
else if (part == "all") { frame(); flip() lid_body(); }
else if (part == "all_white") { frame_inlay(); flip() lid_inlay("white"); }
else if (part == "all_orange") flip() lid_inlay("orange");
else {
  color([0.12, 0.12, 0.13]) frame();
  color("white") frame_inlay();
  color([0.12, 0.12, 0.13]) lid_body();
  color("white") lid_inlay("white");
  color([0.95, 0.55, 0.16]) lid_inlay("orange");
  // board, glass and standoffs for reference
  %translate([glass_x0, glass_y0, lip]) cube([glass_l, glass_w, stack - pcb_t]);
  %translate([0, 0, z_pcb - pcb_t]) cube([pcb_l, pcb_w, pcb_t]);
  %for (h = holes) translate([h[0], h[1], z_pcb]) cylinder(d = 4.5, h = so_h);
  %translate([hdr_c[0] - 25.4, hdr_c[1] - 2.54, z_pcb]) cube([50.8, 5.08, 8.5]);
}
