// MES – 3D-printed console case (FUlabs)
// Parts: part = "tray" | "panel" | "panel_buttons" | "holders" | "assembly"
// Rendered to STL by .github/workflows/case.yml (OpenSCAD).
// All sizes in mm. Measure your modules and adjust the parameters if needed.

part = "assembly";

/* [Case] */
W   = 180;     // width
D   = 130;     // depth
Hf  = 32;      // front height (top of panel)
ang = 12;      // panel slope in degrees
t   = 2.4;     // wall thickness
f   = 2.4;     // floor thickness
T   = 3;       // panel thickness
R   = 4;       // vertical corner radius
gap = 0.3;     // clearance for cut-outs

/* [Inserts and screws] */
ins_d   = 4.2;   // hole for M3 heat-set inserts (approx. 0.5–0.8 below insert OD)
ins_h   = 5.5;   // hole depth
m3_d    = 3.4;   // M3 clearance
csk_d   = 6.6;   // countersink diameter (M3 countersunk screws)

/* [8Encoder] */
enc_w = 128; enc_d = 24;     // unit footprint
enc_u = 28;                  // centre, distance from panel front edge along the slope
enc_post_h = 18;             // holder posts below the panel (unit 22.7 high -> ~1.7 mm foam pad)

/* [Display Waveshare 1.54" 50 x 35] */
dsp_x = -50; dsp_u = 92;     // window centre
dsp_win = 27.72 + 0.7;       // visible area + margin
dsp_pcb_w = 35;              // module width (across)
dsp_slide = 64;              // pocket length: module can slide to centre the LCD under the window
dsp_post_h = 6;

/* [Buttons, panel_buttons only] */
btn_d = 12.3; btn_n = 5; btn_x0 = 8; btn_pitch = 17; btn_u = 92;

/* [Status LED] */
led_x = -8; led_u = 92; led_d = 3.2;

/* [Perfboard with DevKitC] */
pb_x = -40;            // centre
pb_w = 50; pb_l = 68;  // perfboard cut to 50 x 68 (half of a 100 x 70 board)
pb_hole_in = 3.5;      // hole distance from the edges
pb_post_h = 5;
usb_w = 28; usb_h = 10; usb_z = 20.7;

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
  pb_y1 = D - t - 1;  pb_y0 = pb_y1 - pb_l;
  pb_holes = [for (sx = [-1, 1]) for (yy = [pb_y0 + pb_hole_in, pb_y1 - pb_hole_in])
                [pb_x + sx * (pb_w/2 - pb_hole_in), yy]];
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
      translate([0, 0, -6]) cylinder(d = ins_d, h = 7);
    // inserts for the perfboard
    for (p = pb_holes) translate([p[0], p[1], f + pb_post_h - ins_h]) cylinder(d = ins_d, h = ins_h + 1);
    // USB-C opening in the rear wall (both ports of the DevKitC)
    translate([pb_x, D - t - 1, usb_z]) rotate([-90, 0, 0])
      linear_extrude(t + 2) offset(r = 2) offset(delta = -2) square([usb_w, usb_h], center = true);
    // ventilation slots under the board
    for (yy = [pb_y0 + 10 : 8 : pb_y1 - 8]) translate([pb_x - 15, yy, -1])
      linear_extrude(f + 2) offset(r = 1) square([30, 0.1]);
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

module panel(buttons = false) {
  difference() {
    union() {
      linear_extrude(T) rrect(W, L, R);
      // 8Encoder: guide ribs at both ends of the long sides, four holder posts
      for (sx = [-1, 1]) for (sy = [-1, 1]) {
        translate([sx * (enc_w/2 + gap - 8), enc_u + sy * (enc_d/2 + gap + 1), -6 + 0.01])
          translate([-8, -1, 0]) cube([16, 2, 6]);
        translate([sx * 40, enc_u + sy * (enc_d/2 + 4.8), 0]) post(enc_post_h);
      }
      // display: sliding pocket rails and two holder posts
      for (sy = [-1, 1]) {
        translate([dsp_x - dsp_slide/2, dsp_u + sy * (dsp_pcb_w/2 + gap + 1) - 1, -3 + 0.01])
          cube([dsp_slide, 2, 3]);
        translate([dsp_x, dsp_u + sy * (dsp_pcb_w/2 + gap + 4.8), 0]) post(dsp_post_h);
      }
    }
    // cut-outs
    translate([0, enc_u, -30]) linear_extrude(40)
      square([enc_w + 2*gap, enc_d + 2*gap], center = true);
    translate([dsp_x, dsp_u, -1]) linear_extrude(T + 2) square(dsp_win, center = true);
    translate([dsp_x, dsp_u, T - 0.8]) linear_extrude(1, scale = (dsp_win + 1.8) / dsp_win)   // bevel
      square(dsp_win, center = true);
    translate([led_x, led_u, -1]) cylinder(d = led_d, h = T + 2);
    if (buttons) for (i = [0 : btn_n - 1])
      translate([btn_x0 + i * btn_pitch, btn_u, -1]) cylinder(d = btn_d, h = T + 2);
    // countersunk screw holes at the corner columns
    for (c = corners) translate([c[0], pu(c[1]), 0]) {
      translate([0, 0, -1]) cylinder(d = m3_d, h = T + 2);
      translate([0, 0, T - csk_d/2 + m3_d/2 - 0.01]) cylinder(d1 = m3_d, d2 = csk_d, h = csk_d/2 - m3_d/2 + 0.02);
    }
    // engraved labels (0.6 mm)
    translate([0, 0, T - 0.6]) linear_extrude(1) {
      translate([20, 114]) text("MES", size = 9, font = "Liberation Sans:style=Bold");
      translate([74, 114]) text("FUlabs", size = 3.6, font = "Liberation Sans:style=Bold", halign = "right");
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
  translate([0, 28, 0]) bar(2 * (dsp_pcb_w/2 + gap + 4.8) + 9, dsp_pcb_w/2 + gap + 4.8);
}

// ---------------------------------------------------------------- output
module panel_print(b) translate([0, 0, T]) rotate([0, 180, 0]) panel(b);   // face down on the bed

if (part == "tray") tray();
else if (part == "panel") panel_print(false);
else if (part == "panel_buttons") panel_print(true);
else if (part == "holders") holders();
else {
  color("dimgray") tray();
  color("silver") translate([0, 0, Hw]) rotate([a, 0, 0]) panel(true);
}
