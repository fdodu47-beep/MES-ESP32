// MES pro console – sloped desk case for the Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3 + 8Encoder – DoeKlong
// Version 6 (30.12.2026): display moved right, 8Encoder covered by the panel and screwed from behind (as the
// confirmed test piece snap_test.scad), connector plate (connector_plate.scad) in the rear wall, room for the
// PCM1808 module, rounded outer edges, no heat-set inserts anywhere (M3 cuts its own thread in 2.6 mm core holes).
// Version 7 (30.12.2026), look "C": 186 x 132, 26 mm at the front and 53 at the rear (was 34/57); the 8 knobs sit
// centred under the display (labels on screen above each knob); floating base (set back 6 mm at the front and sides);
// crisp corners (R 3); orange side cheeks; grey panel with a dark field round display and knobs; 0.8 mm shadow gap
// between panel and tray; recesses for four rubber feet. Connector plate (interface 2): 140 wide, power switch, a
// third USB-C socket (HOST, for a DC-coupled CV interface in the rack), larger labels inlaid in white.
// Two printed parts plus bars, and the connector plate with its own parts:
//  - tray: walls and floor, printed upright. Rear wall: window and frame for the connector plate. Floor: four
//    posts for the PCM1808 module (audio in) under the 8Encoder, vent slots under the display. Four hollow
//    columns: the panel is screwed from below through the floor (4 x M3 x 8), no screws on top. Two more M3 x 8 from
//    below go into the feet of the connector plate's shelf, so plugging in is taken by the floor.
//  - panel: top plate, printed face down. Display pocket (the display goes in from the top, the glass lies on a
//    ledge, flush with the top; fits as Frank's reference case), 8Encoder cover with knob,
//    LED and switch holes and engraved numbers 1-8, dark field, white lettering and logo, orange bar (inlays 0.6 mm).
//  - cheeks: two side cheeks (orange), printed outer face down, each held by 2 x M3 x 8 from inside the tray.
//  - bars: 2 for the 8Encoder (4 x M3 x 10), 2 for the display. The display bars are screwed to four posts under
//    the panel and with M2.5 x 6 into the threaded standoffs on the board; they pull the glass onto the ledge.
// The board's two USB-C ports (USB, UART) face left; two USB-C panel extensions run from them to the connector plate.
// The board's side buttons (RESET/BOOT/POWER) and the TF slot face the 8Encoder inside and are not reachable outside.
// Parts: part = "tray" | "panel" (panel + bars, grey) | "panel_dark" | "panel_white" | "panel_orange" | "bars" |
// "cheeks" | "assembly". The four "panel*" parts share one origin (one object with four colours in the slicer).
//
// Panel frame: x from the left edge, u along the slope from the front edge, z = 0 underside, z = T top.
// Board data as in mes_pro.scad (Waveshare drawing, measured stack 7.1 mm, standoffs 3.8 mm, M2.5).
// Estimated, to measure before printing: PCM1808 holes, the connector plate items listed in connector_plate.scad.

use <snap_test.scad>
use <connector_plate.scad>
include <doeklong_logo.scad>

part = "assembly";

/* [Case] */
W   = 186;    // width (version 7: wider, so the 8Encoder knobs sit centred under the display)
D   = 132;    // depth
Hf  = 26;     // height at the front (top of the panel); version 7 "C": lower and lighter
Hr  = 53;     // height at the rear (room for the IO module under the display bars)
ang = atan((Hr - Hf) / D);   // panel slope, about 9.5 degrees
t   = 3.0;    // wall thickness
f   = 2.4;    // floor thickness
T   = 3;      // panel thickness (4 mm over the 8Encoder: a 1 mm pad underneath, as the test piece)
R   = 3;      // vertical corner radius (crisp edges)
Rt  = 2;      // rounding of the panel's top edge
gap = 0.3;

/* [Screws, no inserts] */
core_m3 = 2.6; core_h = 6.5;  // M3 cuts its own thread
m3_d  = 3.4;
tube_d = 11; bore_d = 7.5;   // hollow columns in the tray: the panel is screwed from below through them
boss_h = 8;  plate = 3;      // boss under the panel, screw plate at the top of each column
m25_d = 2.9;

/* [8Encoder: cover and holder from snap_test.scad (test print confirmed 30.12.)] */
// version 7: the 8 knobs (13 mm apart) sit centred under the display's active area, so on-screen labels can stand
// right above each knob; knob centre = enc_x + 4.9 (first shaft 23.4 from the Grove end of the 128 mm unit)
aa_off = 0;                  // ESTIMATE: active area centred on the glass (Frank to measure the black borders)
enc_pad = [132, 39];         // 1 mm pad under the panel, just round the holder parts
enc_u = 23;                  // centre along the slope (version 7: 2 mm forward, clear of the display bar)
enc_T = 4;                   // panel thickness of the test piece

/* [Board + display] */
glass_l = 114.4; glass_w = 66.8;
glass_x0 = -3.6; glass_y0 = -3.4;      // glass edge relative to the board (drawing)
stack = 7.1;  so_h = 3.8;              // glass front -> board back, standoff height (measured)
holes = [[5.25, 5], [96.9, 5], [5.25, 55], [96.9, 55]];
c   = 0.15;                            // clearance around the glass (Frank's reference case, which fits well)
// display goes in from the top: the glass lies in a pocket on a ledge (principle and the fits from the reference case,
// own geometry); the bars pull the board down from behind, so the glass is pressed onto the ledge
pocket = 1.35;                         // pocket depth = glass thickness, glass front flush with the top
ledge = [1.8, 7.95, 2.3];              // ledge width under the glass: USB end, far end, long sides
preload = 0.3;                         // posts end this much short: the screws bend the bars a little
disp_shift = 46;                       // display moved right: ~50 mm left of the board for the USB extension plugs
gx0 = t + c + disp_shift;              // glass left edge
enc_x = gx0 + glass_l / 2 + aa_off - 4.9;   // centre across (Grove end on the left, plug room left of it)
gu0 = 50;                              // glass front edge
gu1 = gu0 + glass_w;                   // glass rear edge
function bx(x) = gx0 - glass_x0 + x;
function bu(y) = gu1 + glass_y0 - y;
z_so  = T - stack - so_h;              // end of the standoffs (panel frame)
bar_t = 4;                             // display bar thickness
usb_y = [21.4, 38.6];
usb_z = T - stack - 1.65;              // centre of the USB-C ports (panel frame)
usb_plug = [38, 12.6, 7.6];            // plug of the panel extension (length, width, height)

/* [Rear wall: connector plate] */
cp_x = W / 2;                          // centre of the plate across (seen from the front)
cp_z = 21;                             // centre height of the plate above the bottom

/* [PCM1808 module (audio in), on the floor under the 8Encoder] */
pcm_pos = [100, 10];                   // corner of the module (x, y), between the two 8Encoder bars
pcm_size = [34, 27.2];                 // picture
pcm_hole_in = 2.5; pcm_post_h = 3.5;     // ESTIMATE: holes 2.5 from the edges, M2
core_m2 = 1.6;

/* [Underside: rubber feet] */
rf_d = 13; rf_depth = 1.0;             // recesses for self-adhesive rubber feet (12.7 or 10 mm, about 3.5 high)
rf_in = 22;                            // from the side edges and front/rear edges (clear of the screws)
rf_pos = [[rf_in, 18], [W - rf_in, 18], [rf_in, D - 18], [W - rf_in, D - 18]];

/* [Look "C": floating base, orange side cheeks, dark control field] */
pl = 6; pl_h = 8;                      // base set back pl at the front and sides, 45 degree chamfer up to pl_h (no overhang)
ck = 6;                                // side cheeks, printed separately (orange), 2 x M3 x 8 each from inside the tray
ck_up = 1.5;                           // cheeks stand this much above the panel top
ck_scr = [[35, 16], [100, 22]];        // [y, z] of the cheek screws
// dark field round the display and the knobs (inlay 0.6, second panel colour)
fld = [gx0 - c - 4, enc_u - 15, glass_l + 2 * c + 8, 0];   // x, u, width; the rear edge follows the window
fld_u1 = gu1 + c + 5;

/* [Shadow gap between panel and tray] */
sg = 0.8;                              // the tray's top outer edge steps in sg by sg: a dark line round the panel

$fn = 48;
a  = ang;
L  = D / cos(a);
Hw = Hf - T / cos(a);                  // panel underside at the front
function zp(y) = Hw + y * tan(a);
lab = "Liberation Sans:style=Bold";
// panel screws, all from below: front corners, rear corners moved in (clear of the connector plate frame)
cp = 12;                               // clear of the set-back base (pl + column radius)
screws = [[cp, cp], [W - cp, cp], [W - cp, D - 17], [cp, D - 17]];
function zc(s) = zp(s[1]) - boss_h;    // top of a column = bottom of its boss (horizontal)
module inv() rotate([-a, 0, 0]) translate([0, 0, -Hw]) children();   // tray -> panel frame

module rr(x0, y0, w, d, r) translate([x0, y0]) offset(r = r) offset(delta = -r) square([w, d]);
module on_panel() translate([0, 0, Hw]) rotate([a, 0, 0]) children();
function to_tray(p) = [p[0], p[1] * cos(a) - p[2] * sin(a), Hw + p[1] * sin(a) + p[2] * cos(a)];
// connector plate frame (x across, y up, z into the case) -> tray
module at_plate() multmatrix([[1, 0, 0, cp_x], [0, 0, -1, D - t], [0, 1, 0, cp_z]]) children();
module at_enc() translate([enc_x, enc_u, T - enc_T]) children();

dbar_x = [bx(holes[0][0]), bx(holes[1][0])];
win_u0 = gu0 - c; win_u1 = gu1 + c;
dpost_u = [win_u0 - 2.5, win_u1 + 4.5];   // front posts close to the window: clear of the 8Encoder posts

// ---------------------------------------------------------------- tray
module below_panel() translate([-W, 0, 0]) rotate([90, 0, 90]) linear_extrude(3 * W)
  polygon([[-10, -10], [D + 10, -10], [D + 10, zp(D + 10)], [-10, zp(-10)]]);

module above_panel(dz) translate([-W, 0, 0]) rotate([90, 0, 90]) linear_extrude(3 * W)
  polygon([[-10, zp(-10) - dz], [D + 10, zp(D + 10) - dz], [D + 10, zp(D + 10) + 50], [-10, zp(-10) + 50]]);

module tray() difference() {
  intersection() {
    union() {
      difference() {
        linear_extrude(Hf + D) rr(0, 0, W, D, R);
        translate([0, 0, f]) linear_extrude(Hf + D) rr(t, t, W - 2*t, D - 2*t, R - t);
      }
      for (s = screws) translate([s[0], s[1], 0]) cylinder(d = tube_d, h = zc(s));
      at_plate() frame_add();
      for (dx = [pcm_hole_in, pcm_size[0] - pcm_hole_in], dy = [pcm_hole_in, pcm_size[1] - pcm_hole_in])
        translate([pcm_pos[0] + dx, pcm_pos[1] + dy, f - 0.01]) cylinder(d = 5, h = pcm_post_h + 0.01);
    }
    below_panel();
  }
  for (s = screws) translate([s[0], s[1], 0]) {
    translate([0, 0, -1]) cylinder(d = bore_d, h = zc(s) - plate + 1);       // screwdriver from below
    translate([0, 0, -1]) cylinder(d = m3_d, h = zc(s) + 2);
  }
  at_plate() window_cut();
  // M3 x 8 from below into the feet of the connector plate's shelf (counterbored for the head)
  for (ft = cp_feet()) translate([cp_x + ft[0], D - t - ft[1], -1]) { cylinder(d = m3_d, h = f + 2); cylinder(d = 6.2, h = 1 + 1.2); }
  for (dx = [pcm_hole_in, pcm_size[0] - pcm_hole_in], dy = [pcm_hole_in, pcm_size[1] - pcm_hole_in])
    translate([pcm_pos[0] + dx, pcm_pos[1] + dy, f + pcm_post_h - 5]) cylinder(d = core_m2, h = 6);
  // vent slots in the floor under the right half of the display
  for (x = [120 : 8 : 160]) translate([x, 52, -1]) linear_extrude(f + 2) hull() { circle(d = 2); translate([0, 50]) circle(d = 2); }
  // floating base: front and sides set back, chamfered up to pl_h; the rear stays flush (connector plate)
  difference() {
    translate([-1, -1, -1]) cube([W + 2, D + 2, pl_h + 1]);
    hull() {
      translate([0, 0, -2]) linear_extrude(2 + 2) rr(pl, pl, W - 2 * pl, D + 10, max(R, 2));
      translate([0, 0, pl_h]) linear_extrude(0.01) rr(-0.01, -0.01, W + 0.02, D + 10, R);
    }
  }
  // cheek screws through the side walls (heads inside)
  for (x = [-1, W - t - 1], q = ck_scr) translate([x, q[0], q[1]]) rotate([0, 90, 0]) cylinder(d = m3_d, h = t + 2);
  // rubber feet
  for (p = rf_pos) translate([p[0], p[1], -1]) cylinder(d = rf_d, h = 1 + rf_depth);
  // shadow gap: outer band of the wall top stepped in
  intersection() {
    translate([0, 0, -1]) linear_extrude(Hf + D) difference() { translate([-1, -1]) square([W + 2, D + 2]); offset(delta = -sg) rr(0, 0, W, D, R); }
    above_panel(sg / cos(a));
  }
  // rounded bottom edge (1 mm chamfer)
  difference() {
    translate([-1, -1, -1]) cube([W + 2, D + 2, 2]);
    translate([0, 0, -1]) hull() { linear_extrude(0.01) offset(delta = -1) rr(0, 0, W, D, R); translate([0, 0, 2]) linear_extrude(0.01) rr(0, 0, W, D, R); }
  }
}

// ---------------------------------------------------------------- panel
module post(h) difference() {
  translate([0, 0, -h]) cylinder(d = 7, h = h + 0.01);
  translate([0, 0, -h - 0.01]) cylinder(d = core_m3, h = min(core_h, h - 1));
}

// artwork on the top, cc = "white" | "orange" | "both"; logo and name in the strip left of the display
lw = 36; lx = (gx0 - c - lw) / 2 + 1; lu = 100;
module art(cc = "both") {
  if (cc != "orange") {
    translate([lx, lu]) doeklong_logo_light(lw);
    translate([lx + lw/2, 84]) text("MES pro", size = 5.5, font = lab, halign = "center");
  }
  if (cc != "white") translate([lx, lu]) doeklong_logo_accent(lw);
}
inlay = 0.6;

// panel outline with a rounded top edge
module panel_body() {
  linear_extrude(T - Rt + 0.01) rr(0, 0, W, L, R);
  n = 6;
  for (i = [0 : n - 1]) {
    z1 = Rt * (i + 1) / n;
    translate([0, 0, T - Rt + Rt * i / n]) linear_extrude(Rt / n + 0.01)
      offset(delta = -(Rt - sqrt(Rt * Rt - z1 * z1))) rr(0, 0, W, L, R);
  }
}

module panel_raw() difference() {
  union() {
    panel_body();
    // 8Encoder: 1 mm pad under the panel (4 mm as the test piece), guides, pins, posts
    at_enc() { translate([0, 0, 0]) linear_extrude(enc_T - T + 0.01) offset(r = 4) offset(delta = -4) square(enc_pad, center = true); enc_add(); }
    // bosses for the screws from below (vertical, flat bottom on the column)
    intersection() {
      for (s = screws) inv() translate([s[0], s[1], zc(s)]) cylinder(d = 7, h = boss_h + 4);
      translate([-1, -1, -40]) cube([W + 2, L + 2, 40.5]);
    }
    for (x = dbar_x) for (u = dpost_u) translate([x, u, 0]) post(-z_so - preload);
  }
  at_enc() enc_cut();
  // display: pocket for the glass from the top, opening through the ledge for the board
  translate([0, 0, T - pocket]) linear_extrude(pocket + 1) rr(gx0 - c, win_u0, glass_l + 2*c, glass_w + 2*c, 0.5);
  translate([0, 0, T - 0.4]) linear_extrude(1) offset(delta = 0.4) rr(gx0 - c, win_u0, glass_l + 2*c, glass_w + 2*c, 0.5);
  translate([0, 0, -1]) linear_extrude(T + 1) rr(gx0 + ledge[0], gu0 + ledge[2], glass_l - ledge[0] - ledge[1], glass_w - 2 * ledge[2], 1);
  for (s = screws) inv() translate([s[0], s[1], zc(s) - 0.01]) cylinder(d = core_m3, h = core_h);
  translate([0, 0, T - inlay]) linear_extrude(1) art("both");
}
module field2d() rr(fld[0], fld[1], fld[2], fld_u1 - fld[1], 3);
module field_slab() translate([0, 0, T - inlay]) linear_extrude(inlay + 1) field2d();
module panel() difference() { panel_raw(); field_slab(); }
module panel_inlay(cc) if (cc == "dark") intersection() { panel_raw(); field_slab(); }
  else translate([0, 0, T - inlay]) linear_extrude(inlay) art(cc);

// ---------------------------------------------------------------- side cheeks (x = 0 is the tray's side face)
function ztop(y) = Hf + y * tan(a);
module cheek() difference() {
  translate([-ck, 0, 0]) rotate([90, 0, 90]) linear_extrude(ck + R)
    offset(r = 2) offset(delta = -2) polygon([[0, pl_h], [D, pl_h], [D, ztop(D) + ck_up], [0, Hf + ck_up]]);
  translate([0, 0, -1]) linear_extrude(Hr + 10) rr(0, -1, W, D + 2, R);       // fills the corner radius of the tray
  for (q = ck_scr) translate([-4.5, q[0], q[1]]) rotate([0, 90, 0]) cylinder(d = core_m3, h = 5);
}
module cheeks_in_place() { cheek(); translate([W, 0, 0]) mirror([1, 0, 0]) cheek(); }
module cheek_print() translate([0, 0, ck]) rotate([0, -90, 0]) cheek();    // outer face down

// ---------------------------------------------------------------- bars
module bar(len, hole, th = 3) difference() {
  linear_extrude(th) offset(r = 2) offset(delta = -2) square([len, 8], center = true);
  for (s = [-1, 1]) translate([s * hole, 0, -1]) cylinder(d = m3_d, h = th + 2);
}
dbar_len = dpost_u[1] - dpost_u[0] + 8;
dbar_mid = (dpost_u[0] + dpost_u[1]) / 2;
module dbar(relief) difference() {
  bar(dbar_len, (dpost_u[1] - dpost_u[0]) / 2, bar_t);
  for (h = [holes[0], holes[2]]) translate([bu(h[1]) - dbar_mid, 0, -1]) cylinder(d = m25_d, h = bar_t + 2);
  if (relief) for (y = usb_y) translate([bu(y) - dbar_mid - 7, -5, bar_t - 1.5]) cube([14, 10, 2]);
}
module bars() {
  for (i = [0, 1]) translate([10 + i * 14, 0, 0]) enc_bar();
  for (i = [0, 1]) translate([dbar_len / 2 + 40, i * 12, 0]) dbar(i == 0);
}

// ---------------------------------------------------------------- output
module flip() translate([W, 0, T]) rotate([0, 180, 0]) children();     // panel face down on the bed
module bars_print() translate([10, L + 30, 0]) bars();

module console_mockups() {
  on_panel() {
    color([0.1, 0.2, 0.5]) translate([gx0, gu0, T - 1.2]) cube([glass_l, glass_w, 1.2]);
    color("green") translate([bx(0), bu(60), T - stack]) cube([102.5, 60, 1.6]);
    at_enc() enc_unit_mock();
    for (y = usb_y) color([0.1, 0.1, 0.1]) translate([bx(0) - usb_plug[0], bu(y) - usb_plug[1] / 2, usb_z - usb_plug[2] / 2]) cube(usb_plug);
  }
  color([0.15, 0.35, 0.6]) translate([pcm_pos[0], pcm_pos[1], f + pcm_post_h]) cube([pcm_size[0], pcm_size[1], 1.6]);
  color([0.1, 0.1, 0.1]) for (i = [0 : 3]) translate([pcm_pos[0] + 6 + i * 7, pcm_pos[1] + 14, f + pcm_post_h + 1.6]) cylinder(d = 5, h = 8);
  at_plate() mockups();
}

if (part == "tray") tray();
else if (part == "panel") { flip() panel(); bars_print(); }
else if (part == "panel_white") flip() panel_inlay("white");
else if (part == "panel_dark") flip() panel_inlay("dark");
else if (part == "cheeks") { cheek_print(); translate([0, D + 10, 0]) cheek_print(); }
else if (part == "cheeks_in_place") cheeks_in_place();
else if (part == "inlay_dark_in_place") on_panel() panel_inlay("dark");
else if (part == "panel_orange") flip() panel_inlay("orange");
else if (part == "bars") bars();
else if (part == "tray_in_place") tray();
else if (part == "panel_in_place") on_panel() panel();
else if (part == "inlay_white_in_place") on_panel() panel_inlay("white");
else if (part == "inlay_orange_in_place") on_panel() panel_inlay("orange");
else if (part == "bars_in_place") on_panel() { at_enc() enc_bars_in_place(); for (i = [0 : 1]) translate([dbar_x[i], dbar_mid, z_so - bar_t]) rotate([0, 0, 90]) dbar(i == 0); }
else if (part == "plate_in_place") at_plate() { plate(); bars_in_place(); }
else if (part == "mockups") console_mockups();
else if (part == "mock_display") on_panel() { translate([gx0, gu0, T - 1.2]) cube([glass_l, glass_w, 1.2]); translate([bx(0), bu(60), T - stack]) cube([102.5, 60, 1.6]); }
else if (part == "mock_enc") on_panel() at_enc() enc_unit_mock();
else if (part == "mock_usb") on_panel() for (y = usb_y) translate([bx(0) - usb_plug[0], bu(y) - usb_plug[1] / 2, usb_z - usb_plug[2] / 2]) cube(usb_plug);
else if (part == "mock_pcm") { translate([pcm_pos[0], pcm_pos[1], f + pcm_post_h]) cube([pcm_size[0], pcm_size[1], 1.6]); for (i = [0 : 3]) translate([pcm_pos[0] + 6 + i * 7, pcm_pos[1] + 14, f + pcm_post_h + 1.6]) cylinder(d = 5, h = 8); }
else if (part == "mock_rear") at_plate() mockups();
else if (part == "none") { }
else {
  color([0.15, 0.15, 0.16]) tray();
  color([1, 0.42, 0.07]) cheeks_in_place();
  on_panel() {
    color([0.45, 0.45, 0.48]) panel();
    color([0.06, 0.06, 0.07]) panel_inlay("dark");
    color("white") panel_inlay("white");
    color([1, 0.42, 0.07]) panel_inlay("orange");
    color("silver") at_enc() enc_bars_in_place();
    for (i = [0 : 1]) color("silver") translate([dbar_x[i], dbar_mid, z_so - bar_t]) rotate([0, 0, 90]) dbar(i == 0);
  }
  color([0.35, 0.35, 0.38]) at_plate() { plate(); bars_in_place(); }
  console_mockups();
}
