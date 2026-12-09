// MES – 3D-printed case (DoeKlong), flat top by default (set ang > 0 for a sloped console)
// Parts: part = "tray" | "panel" | "holders" | "all" (all parts on one 256 mm build plate) | "assembly"
// Rendered to STL by .github/workflows/case.yml (OpenSCAD).
// All sizes in mm. Measure your modules and adjust the parameters if needed.

part = "assembly";

/* [Case] */
W   = 156;     // width (8Encoder + room for its cable at the ends)
D   = 94;      // depth
Hf  = 36;      // height at the front (top of panel); with ang = 0 the case is 36 mm high everywhere
ang = 0;       // panel slope in degrees (0 = flat; 12 = console, then Hf = 32 is enough)
t   = 2.4;     // wall thickness
f   = 2.4;     // floor thickness
T   = 3;       // panel thickness
R   = 4;       // vertical corner radius
gap = 0.3;     // clearance for cut-outs

/* [Inserts and screws] */
ins_d   = 3.5;   // hole for M3 heat-set inserts with 4 mm outer diameter
ins_h   = 6.5;   // hole depth
m3_d    = 3.4;   // M3 clearance
csk_d   = 6.6;   // countersink diameter (M3 countersunk screws)

/* [8Encoder] */
enc_w = 128; enc_d = 24;     // unit footprint
enc_u = 25;                  // centre, distance from panel front edge along the slope
enc_post_h = 18;             // holder posts below the panel (unit 22.7 high -> ~1.7 mm foam pad)

/* [Display Waveshare 1.54" 50 x 35] */
dsp_x = 0; dsp_u = 58.5;     // window centre
dsp_win = 27.72 + 0.7;       // visible area + margin
dsp_pcb_w = 35;              // module width (across)
dsp_slide = 64;              // pocket length: module can slide to centre the LCD under the window
dsp_post_h = 6;

/* [Perfboard with DevKitC, USB ports to the left wall] */
pb_x0 = -W/2 + t + 1;  // left edge
pb_y0 = 54;            // front edge
pb_w = 76; pb_l = 28;  // perfboard 76 x 28 (cut from a 100 x 70 board)
pb_hole_in = 3.5;      // hole distance from the edges
pb_post_h = 5;
usb_w = 28; usb_h = 10; usb_z = 20.7;

include <doeklong_logo.scad>

$fn = 48;
a  = ang;
L  = D / cos(a);                 // panel length along the slope
Hw = Hf - T / cos(a);            // panel underside height at the front
function zp(y) = Hw + y * tan(a); // panel underside in the tray
col = 9;                         // corner column size
cx = W/2 - t - col/2;
cy0 = t + col/2;  cy1 = D - t - col/2;
corners = [[-cx, cy0], [cx, cy0], [-cx, cy1], [cx, cy1]];

module rrect(w, d, r) { offset(r = r) offset(delta = -r) translate([-w/2, 0]) square([w, d]); }
module yz_prism(pts, x0, len) translate([x0, 0, 0]) rotate([90, 0, 90]) linear_extrude(len) polygon(pts);

// ---------------------------------------------------------------- tray
module below_panel() yz_prism([[-10, -10], [D + 10, -10], [D + 10, zp(D + 10)], [-10, zp(-10)]], -W, 2 * W);

module tray() {
  pb_holes = [for (xx = [pb_x0 + pb_hole_in, pb_x0 + pb_w - pb_hole_in])
                for (yy = [pb_y0 + pb_hole_in, pb_y0 + pb_l - pb_hole_in]) [xx, yy]];
  difference() {
    intersection() {
      union() {
        difference() {
          linear_extrude(Hf + D) rrect(W, D, R);
          translate([0, t, f]) linear_extrude(Hf + D) rrect(W - 2*t, D - 2*t, max(R - t, 0.6));
        }
        for (c = corners) translate([c[0] - col/2, c[1] - col/2, 0]) cube([col, col, Hf + D]);
        for (p = pb_holes) translate([p[0], p[1], 0]) cylinder(d = 7.5, h = f + pb_post_h);
      }
      below_panel();
    }
    // inserts for the panel screws, perpendicular to the panel
    for (c = corners) translate([c[0], c[1], zp(c[1])]) rotate([a, 0, 0])
      translate([0, 0, -7]) cylinder(d = ins_d, h = 8);
    // inserts for the perfboard
    for (p = pb_holes) translate([p[0], p[1], f + pb_post_h - ins_h]) cylinder(d = ins_d, h = ins_h + 1);
    // USB-C opening in the left wall (both ports of the DevKitC)
    translate([-W/2 - 1, pb_y0 + pb_l/2, usb_z]) rotate([0, 90, 0])
      linear_extrude(t + 2) offset(r = 2) offset(delta = -2) square([usb_h, usb_w], center = true);
    // ventilation slots under the board
    for (xx = [pb_x0 + 14 : 8 : pb_x0 + pb_w - 12]) translate([xx, pb_y0 + 5, -1])
      linear_extrude(f + 2) offset(r = 1) square([0.1, pb_l - 10]);
  }
}

// ---------------------------------------------------------------- panel
// Modelled in place-frame: x across, y = distance along the slope from the front edge,
// top face at z = T, underside at z = 0, posts point to -z.
function pu(y) = y / cos(a);    // tray y -> panel u

module post(h) difference() {
  translate([0, 0, -h]) cylinder(d = 7, h = h + 0.01);
  translate([0, 0, -h - 0.01]) cylinder(d = ins_d, h = ins_h);
}

module panel() {
  difference() {
    union() {
      linear_extrude(T) rrect(W, L, R);
      // 8Encoder: guide ribs at both ends of the long sides, four holder posts
      for (sx = [-1, 1]) for (sy = [-1, 1]) {
        translate([sx * (enc_w/2 + gap - 8), enc_u + sy * (enc_d/2 + gap + 1), -6 + 0.01])
          translate([-8, -1, 0]) cube([16, 2, 6]);
        translate([sx * 40, enc_u + sy * (enc_d/2 + 4.8), 0]) post(enc_post_h);
      }
      // display: sliding pocket rails, holder posts at both ends of the rails
      for (sy = [-1, 1])
        translate([dsp_x - dsp_slide/2, dsp_u + sy * (dsp_pcb_w/2 + gap + 1) - 1, -3 + 0.01])
          cube([dsp_slide, 2, 3]);
      for (sx = [-1, 1]) translate([dsp_x + sx * (dsp_slide/2 + 4.5), dsp_u, 0]) post(dsp_post_h);
    }
    // cut-outs
    translate([0, enc_u, -30]) linear_extrude(40)
      square([enc_w + 2*gap, enc_d + 2*gap], center = true);
    translate([dsp_x, dsp_u, -1]) linear_extrude(T + 2) square(dsp_win, center = true);
    translate([dsp_x, dsp_u, T - 0.8]) linear_extrude(1, scale = (dsp_win + 1.8) / dsp_win)   // bevel
      square(dsp_win, center = true);
    // countersunk screw holes at the corner columns
    for (c = corners) translate([c[0], pu(c[1]), 0]) {
      translate([0, 0, -1]) cylinder(d = m3_d, h = T + 2);
      translate([0, 0, T - csk_d/2 + m3_d/2 - 0.01]) cylinder(d1 = m3_d, d2 = csk_d, h = csk_d/2 - m3_d/2 + 0.02);
    }
    // engraved labels (0.6 mm)
    translate([0, 0, T - 0.6]) linear_extrude(1) {
      translate([-20, dsp_u - 6]) text("MES", size = 12, font = "Liberation Sans:style=Bold", halign = "right");
      translate([20, dsp_u - 48 * doeklong_logo_ratio / 2]) doeklong_logo(48);
    }
  }
}

// ---------------------------------------------------------------- holders
module bar(len, hole) difference() {
  linear_extrude(3) offset(r = 2) offset(delta = -2) square([len, 8], center = true);
  for (s = [-1, 1]) translate([s * hole, 0, -1]) cylinder(d = m3_d, h = 5);
}
module holders() {
  for (i = [0, 1]) translate([0, i * 14, 0]) bar(2 * (enc_d/2 + 4.8) + 9, enc_d/2 + 4.8);
  translate([0, 28, 0]) bar(dsp_slide + 9 + 9, dsp_slide/2 + 4.5);
}

// ---------------------------------------------------------------- output
module panel_print() translate([0, 0, T]) rotate([0, 180, 0]) panel();   // face down on the bed

if (part == "tray") tray();
else if (part == "panel") panel_print();
else if (part == "holders") holders();
else if (part == "all") {                     // all parts laid out for one print (A1/P1S bed 256 x 256)
  translate([0, -122, 0]) tray();
  translate([0, -24, 0]) panel_print();
  translate([0, 98, 0]) holders();
}
else {
  color("dimgray") tray();
  color("silver") translate([0, 0, Hw]) rotate([a, 0, 0]) panel();
}
