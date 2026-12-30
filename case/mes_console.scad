// MES pro console – sloped desk case for the Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3 + 8Encoder – DoeKlong
// Two printed parts plus four holder bars:
//  - tray: walls and floor, printed upright. Left wall: openings for the two USB-C ports of the board
//    (engraved "USB" / "UART"). Rear wall: MIDI IN/OUT and AUDIO IN/OUT (3.5 mm jacks with M6 thread),
//    optional opening for an RJ45 socket (link to a Eurorack CV/Gate module, cv_link = true).
//    Four hollow columns: the panel is screwed from below through the floor (4 x M3 x 8), no screws on top.
//  - panel: top plate, printed face down. Display window (glass flush with the top), 8Encoder cut-out,
//    white lettering and logo, orange logo bar (inlays 0.6 mm deep, in the first layers).
//  - bars: 2 for the 8Encoder (as in mes_case.scad), 2 for the display. The display bars are screwed to four
//    posts under the panel and with M2.5 x 6 into the threaded standoffs that are already on the board, so the
//    board hangs from the panel with the glass flush in the window.
// The board lies with its USB-C edge against the left wall. Its side buttons (RESET/BOOT/POWER) and the TF slot
// then face the 8Encoder inside the case and cannot be reached from outside.
// Parts: part = "tray" | "panel" (panel + bars, black) | "panel_white" | "panel_orange" | "bars" | "assembly"
// The three "panel*" parts share one origin (one object with three parts in the slicer).
//
// Panel frame: x from the left edge, u along the slope from the front edge, z = 0 underside, z = T top.
// Board data as in mes_pro.scad (Waveshare drawing, measured stack 7.1 mm, standoffs 3.8 mm, M2.5).

part = "assembly";

/* [Case] */
W   = 170;    // width
D   = 132;    // depth
Hf  = 34;     // height at the front (top of the panel)
ang = 10;     // panel slope in degrees
t   = 3.0;    // wall thickness
f   = 2.4;    // floor thickness
T   = 3;      // panel thickness
R   = 4;      // vertical corner radius
gap = 0.3;    // clearance for cut-outs

/* [Inserts and screws] */
ins_d = 3.5;  ins_h = 6.5;   // M3 heat-set inserts, 4 mm outer diameter
m3_d  = 3.4;                 // M3 clearance
tube_d = 11; bore_d = 7.5;   // hollow columns in the tray: the panel is screwed from below through them
boss_h = 8;  plate = 3;      // boss under the panel (insert), screw plate at the top of each column
m25_d = 2.9;                 // M2.5 clearance (bars to the board standoffs)

/* [8Encoder 128 x 24, unit sits flush in the panel] */
enc_w = 128; enc_d = 24;
enc_x = 84;                  // centre across (left end 20 mm from the edge: room for the Grove plug, which is on the left)
enc_u = 25;                  // centre along the slope
enc_body = 8;                // height of the unit without shafts and knobs (maker's drawing: 8 mm, 25 with knobs)
enc_r = 4;                   // corner radius of the unit (maker's drawing)
enc_foam = 1.5;              // foam pad between the unit and the holder bars
enc_post_h = enc_body - T + enc_foam;   // holder posts under the panel (top of the unit flush with the panel)
enc_post_x = 40;             // posts at enc_x +- this (clear of the display posts)
enc_k0 = 23.4; enc_pitch = 13;   // first shaft from the left (Grove) end of the unit, shaft pitch (maker's drawing)

/* [Board + display] */
glass_l = 114.4; glass_w = 66.8;
glass_x0 = -3.6; glass_y0 = -3.4;      // glass edge relative to the board (drawing)
stack = 7.1;  so_h = 3.8;              // glass front -> board back, standoff height (measured)
holes = [[5.25, 5], [96.9, 5], [5.25, 55], [96.9, 55]];
c   = 0.4;                             // clearance around the glass
disp_shift = 10;                       // display moved away from the left wall (USB plugs reach in through short tunnels)
gx0 = t + c + disp_shift;              // glass left edge (USB side towards the left wall)
gu0 = 50;                              // glass front edge
gu1 = gu0 + glass_w;                   // glass rear edge
// board (seen from the back in the drawing) -> panel frame: USB edge left, 40-pin header at the rear
function bx(x) = gx0 - glass_x0 + x;
function bu(y) = gu1 + glass_y0 - y;
z_so  = T - stack - so_h;              // end of the standoffs (panel frame)
bar_t = 4;                             // display bar thickness
usb_y = [21.4, 38.6]; usb_w = 12.5; usb_h = 7.0;
usb_z = T - stack - 1.65;              // centre of the USB-C ports (panel frame)
tun_wall = 1.6;                        // wall of the USB tunnels

/* [Rear wall] */
jack_d = 6.2;                          // 3.5 mm panel jacks with M6 thread
jack_z = 20;                           // height above the floor
jacks  = [[100, "IN"], [116, "OUT"], [138, "IN"], [154, "OUT"]];   // x from the left (seen from the front)
cv_link = false;                       // RJ45 opening for the Eurorack link
rj_x = 60; rj_w = 16.5; rj_h = 14;

include <doeklong_logo.scad>

$fn = 48;
a  = ang;
L  = D / cos(a);
Hw = Hf - T / cos(a);                  // panel underside at the front
function zp(y) = Hw + y * tan(a);
function pu(y) = y / cos(a);
lab = "Liberation Sans:style=Bold";
// panel screws, all from below (nothing visible on top): front corners, rear right corner, rear middle
// (the rear left corner holds the display post)
cp = t + 5;
screws = [[cp, cp], [W - cp, cp], [W - cp, D - cp], [57, D - cp]];
function zc(s) = zp(s[1]) - boss_h;    // top of a column = bottom of its boss (horizontal)
module inv() rotate([-a, 0, 0]) translate([0, 0, -Hw]) children();   // tray -> panel frame

module rr(x0, y0, w, d, r) translate([x0, y0]) offset(r = r) offset(delta = -r) square([w, d]);
module on_panel() translate([0, 0, Hw]) rotate([a, 0, 0]) children();
// panel frame point -> tray coordinates
function to_tray(p) = [p[0], p[1] * cos(a) - p[2] * sin(a), Hw + p[1] * sin(a) + p[2] * cos(a)];

// display bars and their posts (panel frame)
dbar_x = [bx(holes[0][0]), bx(holes[1][0])];
win_u0 = gu0 - c; win_u1 = gu1 + c;
dpost_u = [win_u0 - 4.5, win_u1 + 4.5];

// ---------------------------------------------------------------- tray
module below_panel() translate([-W, 0, 0]) rotate([90, 0, 90]) linear_extrude(3 * W)
  polygon([[-10, -10], [D + 10, -10], [D + 10, zp(D + 10)], [-10, zp(-10)]]);

module tray() difference() {
  intersection() {
    union() {
      difference() {
        linear_extrude(Hf + D) rr(0, 0, W, D, R);
        translate([0, 0, f]) linear_extrude(Hf + D) rr(t, t, W - 2*t, D - 2*t, max(R - t, 0.6));
      }
      for (s = screws) translate([s[0], s[1], 0]) cylinder(d = tube_d, h = zc(s));
      // USB tunnels from the left wall to just short of the board edge (guide the plugs)
      if (disp_shift > 0) for (y = usb_y) on_panel() translate([t - 0.01, bu(y), usb_z]) rotate([0, 90, 0])
        linear_extrude(bx(0) - 1.5 - t) offset(r = 2 + tun_wall) offset(delta = -2) square([usb_h, usb_w], center = true);
    }
    below_panel();
  }
  for (s = screws) translate([s[0], s[1], 0]) {
    translate([0, 0, -1]) cylinder(d = bore_d, h = zc(s) - plate + 1);       // screwdriver from below
    translate([0, 0, -1]) cylinder(d = m3_d, h = zc(s) + 2);
  }
  // USB-C in the left wall, labels below
  for (i = [0 : 1]) {
    on_panel() translate([-1, bu(usb_y[i]), usb_z]) rotate([0, 90, 0])
      linear_extrude(bx(0)) offset(r = 2) offset(delta = -2) square([usb_h, usb_w], center = true);
    p = to_tray([0, bu(usb_y[i]), usb_z]);
    multmatrix([[0, 0, 1, -0.01], [-1, 0, 0, p[1]], [0, 1, 0, p[2] - 8]]) linear_extrude(0.61)
      text(["USB", "UART"][i], size = 3.5, font = lab, halign = "center", valign = "center");
  }
  // rear wall: jacks and labels (text reads correctly from behind)
  for (j = jacks) {
    translate([j[0], D - t - 1, jack_z]) rotate([-90, 0, 0]) cylinder(d = jack_d, h = t + 2);
    multmatrix([[-1, 0, 0, j[0]], [0, 0, -1, D + 0.01], [0, 1, 0, jack_z + 7.5]]) linear_extrude(0.61)
      text(j[1], size = 3, font = lab, halign = "center", valign = "center");
  }
  for (g = [[108, "MIDI"], [146, "AUDIO"]])
    multmatrix([[-1, 0, 0, g[0]], [0, 0, -1, D + 0.01], [0, 1, 0, jack_z + 14]]) linear_extrude(0.61)
      text(g[1], size = 3.5, font = lab, halign = "center", valign = "center");
  if (cv_link) {
    translate([rj_x - rj_w/2, D - t - 1, jack_z - rj_h/2]) cube([rj_w, t + 2, rj_h]);
    multmatrix([[-1, 0, 0, rj_x], [0, 0, -1, D + 0.01], [0, 1, 0, jack_z + 12]]) linear_extrude(0.61)
      text("CV", size = 3.5, font = lab, halign = "center", valign = "center");
  }
  // vent slots in the floor under the display
  for (x = [30 : 8 : 94]) translate([x, 62, -1]) linear_extrude(f + 2) hull() { circle(d = 2); translate([0, 40]) circle(d = 2); }
}

// ---------------------------------------------------------------- panel
module post(h) difference() {
  translate([0, 0, -h]) cylinder(d = 7, h = h + 0.01);
  translate([0, 0, -h - 0.01]) cylinder(d = ins_d, h = min(ins_h, h - 1));
}

// artwork on the top, c = "white" | "orange" | "both"
module art(cc = "both") {
  lx = 131; lu = 104; lw = 34;
  if (cc != "orange") {
    translate([lx, lu]) doeklong_logo_light(lw);
    translate([lx + lw/2, 86]) text("MES pro", size = 5.5, font = lab, halign = "center");
  }
  if (cc != "white") translate([lx, lu]) doeklong_logo_accent(lw);
  // numbers 1-8 in front of the 8Encoder
  if (cc != "orange") for (i = [0 : 7])
    translate([enc_x - enc_w/2 + enc_k0 + i * enc_pitch, enc_u - enc_d/2 - 7])
      text(str(i + 1), size = 3.5, font = lab, halign = "center");
}
inlay = 0.6;

module panel() difference() {
  union() {
    linear_extrude(T) rr(0, 0, W, L, R);
    // 8Encoder: guide ribs at the ends of the long sides, four holder posts
    for (sx = [-1, 1]) for (sy = [-1, 1]) {
      translate([enc_x + sx * (enc_w/2 + gap - 8), enc_u + sy * (enc_d/2 + gap + 1), -6 + 0.01])
        translate([-8, -1, 0]) cube([16, 2, 6]);
      translate([enc_x + sx * enc_post_x, enc_u + sy * (enc_d/2 + 4.8), 0]) post(enc_post_h);
    }
    // bosses for the screws from below (vertical, flat bottom on the column)
    intersection() {
      for (s = screws) inv() translate([s[0], s[1], zc(s)]) cylinder(d = 7, h = boss_h + 4);
      translate([-1, -1, -40]) cube([W + 2, L + 2, 40.5]);
    }
    // display: four posts beyond the glass, the bars hang the board from them
    for (x = dbar_x) for (u = dpost_u) translate([x, u, 0]) post(-z_so);
  }
  translate([enc_x, enc_u, -30]) linear_extrude(40) offset(r = enc_r + gap) offset(delta = -enc_r - gap) square([enc_w + 2*gap, enc_d + 2*gap], center = true);
  // display window, glass flush with the top, small bevel
  translate([0, 0, -1]) linear_extrude(T + 2) rr(gx0 - c, win_u0, glass_l + 2*c, glass_w + 2*c, 1);
  translate([0, 0, T - 0.5]) linear_extrude(1) offset(delta = 0.5) rr(gx0 - c, win_u0, glass_l + 2*c, glass_w + 2*c, 1);
  for (s = screws) inv() translate([s[0], s[1], zc(s) - 0.01]) cylinder(d = ins_d, h = ins_h);
  translate([0, 0, T - inlay]) linear_extrude(1) art("both");
}
module panel_inlay(cc) translate([0, 0, T - inlay]) linear_extrude(inlay) art(cc);

// ---------------------------------------------------------------- bars
module bar(len, hole, th = 3) difference() {
  linear_extrude(th) offset(r = 2) offset(delta = -2) square([len, 8], center = true);
  for (s = [-1, 1]) translate([s * hole, 0, -1]) cylinder(d = m3_d, h = th + 2);
}
// display bar along u, top face (towards the board) at z = bar_t; reliefs over the USB-C ports
dbar_len = dpost_u[1] - dpost_u[0] + 9;
dbar_mid = (dpost_u[0] + dpost_u[1]) / 2;
module dbar(relief) difference() {
  bar(dbar_len, (dpost_u[1] - dpost_u[0]) / 2, bar_t);
  for (h = [holes[0], holes[2]]) translate([bu(h[1]) - dbar_mid, 0, -1]) cylinder(d = m25_d, h = bar_t + 2);
  if (relief) for (y = usb_y) translate([bu(y) - dbar_mid - 7, -5, bar_t - 1.5]) cube([14, 10, 2]);
}
module bars() {
  for (i = [0, 1]) translate([25, i * 12, 0]) bar(2 * (enc_d/2 + 4.8) + 9, enc_d/2 + 4.8);
  for (i = [0, 1]) translate([dbar_len / 2, 24 + i * 12, 0]) dbar(i == 0);
}

// ---------------------------------------------------------------- output
module flip() translate([W, 0, T]) rotate([0, 180, 0]) children();     // panel face down on the bed
module bars_print() translate([10, L + 8, 0]) bars();

if (part == "tray") tray();
else if (part == "panel") { flip() panel(); bars_print(); }
else if (part == "panel_white") flip() panel_inlay("white");
else if (part == "panel_orange") flip() panel_inlay("orange");
else if (part == "bars") bars();
else {
  color([0.15, 0.15, 0.16]) tray();
  on_panel() {
    color([0.2, 0.2, 0.22]) panel();
    color("white") panel_inlay("white");
    color([1, 0.42, 0.07]) panel_inlay("orange");
    // mock-ups: glass, encoders, display bars
    color([0.1, 0.2, 0.5]) translate([gx0, gu0, T - 1.2]) cube([glass_l, glass_w, 1.2]);
    color("green") translate([bx(0), bu(60), T - stack]) cube([102.5, 60, 1.6]);
    for (i = [0 : 7]) color([0.3, 0.3, 0.3]) translate([enc_x - enc_w/2 + enc_k0 + i * enc_pitch, enc_u, T]) cylinder(d = 10, h = 25 - enc_body - (T - enc_body));
    color([0.4, 0.4, 0.45]) translate([enc_x - enc_w/2, enc_u - enc_d/2, T - enc_body]) cube([enc_w, enc_d, enc_body]);
    for (i = [0 : 1]) color("silver") translate([dbar_x[i], dbar_mid, z_so - bar_t]) rotate([0, 0, 90]) dbar(i == 0);
  }
}
