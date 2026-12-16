// MES pro – flat minimal case for the Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3 – DoeKlong
// A front frame holds the cover glass by its edge; the board goes in from the back, a flat lid on top of the walls
// presses it against the frame with four posts and is held by four M3 countersunk screws in the corners (outside the board).
// Openings: 2 x USB-C (side), TF card (top), three flexible buttons for RESET / BOOT / POWER (top),
// 40-pin header in the lid (for the ribbon cable), microphones, vent slots over the P4 module.
// Colours: black frame and lid, white lettering and logo square, orange logo bar (inlays 0.6 mm deep in the lid).
// Parts: part = "frame" | "lid" (black) | "lid_white" | "lid_orange" |
//               "all" (black: frame + lid) | "all_white" | "all_orange" | "assembly"
// "all*" are in print orientation (frame front face down, lid outer face down) and share one origin.
//
// Coordinates follow the board drawing seen from the BACK: x from the board edge with the USB-C ports,
// y from the edge with the 40-pin header; z = 0 is the front face of the case.
// Board data: Waveshare outline drawing (PCB 102.5 x 60, glass 114.4 x 66.8). Check `stack` on your board!

part = "assembly";

/* [Board] */
pcb_l = 102.5;  pcb_w = 60;  pcb_t = 1.6;
glass_l = 114.4; glass_w = 66.8;
glass_x0 = -3.6;          // glass edge beyond the USB side of the board (drawing: about 3.0 to 4.2)
glass_y0 = -3.4;          // glass centred across the board
stack  = 8.0;             // front of the glass to the back (component side) of the board – MEASURE
comp_h = 5.5;             // free height above the board (USB-C, TF, module, buttons, connectors)
holes  = [[5.25, 5], [96.9, 5], [5.25, 55], [96.9, 55]];   // board mounting holes
pin_d  = 2.0;             // locating pins in the board holes

/* [Case] */
t   = 2.4;    // wall
lip = 1.2;    // front frame in front of the glass
over = 1.5;   // frame covers the glass edge (the display starts ~4.9 mm inside the glass)
c   = 0.6;    // clearance around the glass
lid = 2.0;    // lid thickness
R   = 3;      // outer corner radius

/* [Screws] */
boss_r = 3.25;
boss_in = 1.5;            // boss centre from the inner corner
screw_hole = 2.6;         // M3 screws formed directly into PETG (3.5–4.0 for heat-set inserts)
m3_d = 3.4;  csk_d = 6.4;  // M3 countersunk (DIN 7991 / ISO 10642), e.g. M3 x 8

include <doeklong_logo.scad>

$fn = 48;
px0 = glass_x0 - c;  px1 = glass_x0 + glass_l + c;      // pocket (inner size)
py0 = glass_y0 - c;  py1 = glass_y0 + glass_w + c;
ox0 = px0 - t; ox1 = px1 + t; oy0 = py0 - t; oy1 = py1 + t;
z_pcb = lip + stack;          // back of the board
z_l   = z_pcb + comp_h;       // top of the walls = underside of the lid
H     = z_l + lid;            // total height

module rbox(x0, y0, x1, y1, r) translate([x0, y0]) offset(r = r) offset(delta = -r) square([x1 - x0, y1 - y0]);

bosses = [[px0 + boss_in, py0 + boss_in], [px1 - boss_in, py0 + boss_in],
          [px0 + boss_in, py1 - boss_in], [px1 - boss_in, py1 - boss_in]];
corners = [[px0, py0], [px1, py0], [px0, py1], [px1, py1]];

// openings
usb_y = [21.4, 38.6];  usb_w = 12.5; usb_h = 7.0;   // USB-C plug overmold
tf_x = 50.5;  tf_w = 17;                            // TF card (push-push), top edge (y = pcb_w)
btn_x = [pcb_l - 23 - 2*8.35, pcb_l - 23 - 8.35, pcb_l - 23];   // RESET, BOOT, POWER (side buttons, top edge)
btn_z = z_pcb + 1.5;
tab_w = 5; tab_slot = 0.6;
mics = [[11.2, 2.2], [11.2, 57.8]];
hdr_c = [58.67, 3.75]; hdr_open = [58, 10];          // 2 x 20 header, room for the ribbon plug
vent_x = [52, 56, 60, 64, 68]; vent_y = [22, 38];

module frame() difference() {
  union() {
    difference() {
      linear_extrude(z_l) rbox(ox0, oy0, ox1, oy1, R);
      translate([0, 0, lip]) linear_extrude(z_l) rbox(px0, py0, px1, py1, 0.8);
    }
    // corner bosses with a 45° cone below them (prints without support, front face down)
    for (i = [0 : 3]) hull() {
      translate([bosses[i][0], bosses[i][1], z_pcb + 0.5]) cylinder(r = boss_r, h = z_l - z_pcb - 0.5);
      translate([corners[i][0], corners[i][1], z_pcb + 0.5 - 5.5]) cylinder(r = 0.1, h = 0.1);
    }
  }
  // display window with a chamfer at the front
  hull() {
    translate([0, 0, -0.01]) linear_extrude(0.01)
      rbox(glass_x0 + over - 1, glass_y0 + over - 1, glass_x0 + glass_l - over + 1, glass_y0 + glass_w - over + 1, 2);
    translate([0, 0, lip - 0.2]) linear_extrude(0.4)
      rbox(glass_x0 + over, glass_y0 + over, glass_x0 + glass_l - over, glass_y0 + glass_w - over, 1);
  }
  // screw holes
  for (b = bosses) translate([b[0], b[1], z_pcb]) cylinder(d = screw_hole, h = z_l);
  // USB-C, side wall at x = px0
  for (y = usb_y) translate([ox0 - 1, y, z_pcb + 1.65]) rotate([0, 90, 0])
    linear_extrude(t + 2) offset(r = 2) offset(delta = -2) square([usb_h, usb_w], center = true);
  // TF card, top wall
  translate([tf_x - tf_w/2, py1 - 1, z_pcb - 0.4]) cube([tf_w, t + 2, 3.4]);
  // U-shaped slots around the button tabs (hinge at the front, free end at the back)
  for (x = btn_x) translate([0, py1 - 1, 0]) difference() {
    translate([x - tab_w/2 - tab_slot, 0, btn_z - 7]) cube([tab_w + 2*tab_slot, t + 2, 9.5]);
    translate([x - tab_w/2, -1, btn_z - 7 - 1]) cube([tab_w, t + 4, 9.5 + 1 - tab_slot]);
  }
}

// nubs on the button tabs, reaching to the switches at the board edge (+0.3 mm play);
// sloped underneath so they print without support
module tabs_nubs() for (x = btn_x) hull() {
  translate([x - 1.5, pcb_w + 0.3, btn_z - 1.2]) cube([3, py1 - pcb_w - 0.3 + 0.5, 2.4]);
  translate([x - 1.5, py1, btn_z - 3.5]) cube([3, 0.5, 0.1]);
}

module case_frame() union() { frame(); tabs_nubs(); }

inlay = 0.6;

// 2D artwork on the outside of the lid as seen from the back, c = "white" | "orange" | "both"
module lid_art(c = "both") {
  if (c != "orange") {
    translate([6, 46]) doeklong_logo_light(62);
    translate([24, 25]) text("MES pro", size = 7, font = "Liberation Sans:style=Bold", halign = "center");
  }
  if (c != "white") translate([6, 46]) doeklong_logo_accent(62);
}

// lid in assembly position (z_l .. H)
module lid_body() difference() {
  union() {
    translate([0, 0, z_l]) linear_extrude(lid) rbox(ox0, oy0, ox1, oy1, R);
    for (h = holes) translate([h[0], h[1], z_pcb]) {
      cylinder(d = 5, h = comp_h + 0.1);
      translate([0, 0, -1.2]) cylinder(d = pin_d, h = 1.3);
    }
  }
  for (b = bosses) translate([b[0], b[1], z_l - 1]) {
    cylinder(d = m3_d, h = lid + 2);
    translate([0, 0, 1 + lid - (csk_d - m3_d)/2]) cylinder(d1 = m3_d, d2 = csk_d, h = (csk_d - m3_d)/2 + 0.01);
    translate([0, 0, 1 + lid]) cylinder(d = csk_d, h = 1);
  }
  translate([hdr_c[0], hdr_c[1], z_l - 1]) linear_extrude(lid + 2)
    offset(r = 1) offset(delta = -1) square(hdr_open, center = true);
  for (m = mics) translate([m[0], m[1], z_l - 1]) cylinder(d = 1.6, h = lid + 2);
  for (x = vent_x) translate([x, 0, z_l - 1]) linear_extrude(lid + 2)
    hull() { translate([0, vent_y[0]]) circle(d = 1.8); translate([0, vent_y[1]]) circle(d = 1.8); }
  translate([0, 0, H - inlay]) linear_extrude(inlay + 1) lid_art("both");
}
module lid_inlay(cc) translate([0, 0, H - inlay]) linear_extrude(inlay) lid_art(cc);

// print orientation: lid flipped (outer face on the bed), placed beside the frame
dy = oy1 - oy0 + 8;
module flip() translate([0, oy1 + dy + oy0, H]) rotate([180, 0, 0]) children();

if (part == "frame") case_frame();
else if (part == "lid") flip() lid_body();
else if (part == "lid_white") flip() lid_inlay("white");
else if (part == "lid_orange") flip() lid_inlay("orange");
else if (part == "all") { case_frame(); flip() lid_body(); }
else if (part == "all_white") flip() lid_inlay("white");
else if (part == "all_orange") flip() lid_inlay("orange");
else {
  color([0.12, 0.12, 0.13]) case_frame();
  color([0.12, 0.12, 0.13]) lid_body();
  color("white") lid_inlay("white");
  color([0.95, 0.55, 0.16]) lid_inlay("orange");
  // board and glass for reference
  %translate([glass_x0, glass_y0, lip]) cube([glass_l, glass_w, stack - pcb_t]);
  %translate([0, 0, z_pcb - pcb_t]) cube([pcb_l, pcb_w, pcb_t]);
}
