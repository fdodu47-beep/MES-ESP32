// MES pro – flat minimal case for the Waveshare ESP32-P4-WIFI6-Touch-LCD-4.3 – DoeKlong
// One rigid shell: 3 mm walls and a closed back. The board goes in from the front, glass up; the glass sits flush
// with the rim (the rim stands 0.3 mm proud to protect the edge). Four M2.5 x 8 countersunk screws go from the back
// through spacers into the threaded standoffs that are already on the board. No frame, no loose parts.
// Openings: 2 x USB-C (side), TF card and three push buttons for RESET / BOOT / POWER (top; separate small parts,
// put them into the wall from the inside before the board goes in),
// 40-pin header in the back (for the ribbon cable), microphones, vent slots over the P4 module.
// Labels "USB", "UART", "SD", "RST", "BOOT", "PWR" are engraved in the side walls next to the openings (no colour change).
// Colours: black shell, white lettering and logo square on the back, orange logo bar (inlays 0.6 mm deep).
// Parts: part = "all" (black shell + 3 buttons) | "all_white" | "all_orange" | "shell" | "buttons" | "assembly"
// "all*" are in print orientation (back on the bed) and share one origin.
//
// Coordinates follow the board drawing seen from the BACK: x from the board edge with the USB-C ports,
// y from the edge with the 40-pin header; z = 0 is the front of the glass, z grows towards the back.
// Board data: Waveshare outline drawing (PCB 102.5 x 60, glass 114.4 x 66.8), measured on the real board:
// front of the glass to the back of the board 7.1 mm, standoffs 3.8 mm, thread M2.5.

part = "assembly";

/* [Board] */
pcb_l = 102.5;  pcb_w = 60;  pcb_t = 1.6;
glass_l = 114.4; glass_w = 66.8;
glass_x0 = -3.6;          // glass edge beyond the USB side of the board (drawing: about 3.0 to 4.2)
glass_y0 = -3.4;          // glass centred across the board
stack  = 7.1;             // front of the glass to the back (component side) of the board (measured)
so_h   = 3.8;             // height of the threaded standoffs on the back of the board (measured, M2.5)
clear  = 5.5;             // free height between the board and the back (USB-C, connectors, inductors)
holes  = [[5.25, 5], [96.9, 5], [5.25, 55], [96.9, 55]];   // board mounting holes = standoffs

/* [Case] */
t    = 3.0;   // wall
back = 2.4;   // back plate
rim  = 0.3;   // rim above the glass
c    = 0.4;   // clearance around the glass
R    = 4;     // outer corner radius
ch   = 0.8;   // chamfer on the outer front edge

/* [Screws into the standoffs] */
scr_d = 2.9;  csk_d = 5.4;   // M2.5 x 8 countersunk (ISO 10642)

include <doeklong_logo.scad>

$fn = 48;
px0 = glass_x0 - c;  px1 = glass_x0 + glass_l + c;      // pocket (inner size)
py0 = glass_y0 - c;  py1 = glass_y0 + glass_w + c;
ox0 = px0 - t; ox1 = px1 + t; oy0 = py0 - t; oy1 = py1 + t;
z_pcb = stack;                    // back of the board
spacer = max(0, clear - so_h);    // spacers on the back plate under the standoffs
z_b   = z_pcb + so_h + spacer;    // inside of the back plate
H     = z_b + back;               // back face
Z0    = -rim;                     // front face of the rim

module rbox(x0, y0, x1, y1, r) translate([x0, y0]) offset(r = r) offset(delta = -r) square([x1 - x0, y1 - y0]);

// openings
usb_y = [21.4, 38.6];  usb_w = 12.5; usb_h = 7.0;   // USB-C plug overmold
tf_x = 50.5;  tf_w = 17;                            // TF card (push-push), top edge (y = pcb_w)
btn_x = [pcb_l - 23 - 2*8.35, pcb_l - 23 - 8.35, pcb_l - 23];   // RESET, BOOT, POWER (side buttons, top edge)
btn_z = z_pcb + 1.5;
// push buttons: a cap through the wall and a thicker base inside that reaches the switch and stops the button
cap_w = 5.0; cap_h = 3.2; cap_out = 0.6;     // cap size (along the wall x height) and how far it stands out
base_w = 7.0; base_h = 5.0;
btn_play = 0.6;                              // gap to the switch (the board must slide past when it goes in)
btn_fit = 0.15;                              // clearance of the cap in the wall (snug, so the buttons stay in)
base_t = py1 - pcb_w - btn_play;             // base thickness: inner wall face to just short of the switch
mics = [[11.2, 2.2], [11.2, 57.8]];
hdr_c = [58.67, 3.75]; hdr_open = [58, 10];          // 2 x 20 header, room for the ribbon plug
vent_x = [52, 56, 60, 64, 68]; vent_y = [22, 38];

lab = "Liberation Sans:style=Bold";
eng = 0.6;            // depth of the engraved labels
lab_z = 3.2;          // labels between the openings and the front (front = up when the case lies on its back)

// engraved labels, upright when the case lies on its back with the display up
module labels() {
  // USB side wall (x = ox0): text runs along +y
  multmatrix([[0, 0, 1, ox0 - 0.01], [1, 0, 0, 0], [0, -1, 0, 0]])
    for (i = [0 : 1]) translate([usb_y[i], -lab_z]) linear_extrude(eng + 0.01)
      text(["USB", "UART"][i], size = 3, font = lab, halign = "center", valign = "center");
  // top wall (y = oy1): text runs along +x
  multmatrix([[1, 0, 0, 0], [0, 0, -1, oy1 + 0.01], [0, -1, 0, 0]]) {
    for (i = [0 : 2]) translate([btn_x[i], -lab_z]) linear_extrude(eng + 0.01)
      text(["RST", "BOOT", "PWR"][i], size = 2.0, font = lab, halign = "center", valign = "center");
    translate([tf_x, -lab_z]) linear_extrude(eng + 0.01) text("SD", size = 3, font = lab, halign = "center", valign = "center");
  }
}

// 2D artwork on the back as seen from the back, c = "white" | "orange" | "both"
module back_art(c = "both") {
  if (c != "orange") {
    translate([6, 46]) doeklong_logo_light(62);
    translate([24, 25]) text("MES pro", size = 7, font = lab, halign = "center");
  }
  if (c != "white") translate([6, 46]) doeklong_logo_accent(62);
}
inlay = 0.6;

module shell() difference() {
  union() {
    difference() {
      // outer body with a chamfer at the front edge
      hull() {
        translate([0, 0, Z0]) linear_extrude(0.01) offset(delta = -ch) rbox(ox0, oy0, ox1, oy1, R);
        translate([0, 0, Z0 + ch]) linear_extrude(H - Z0 - ch) rbox(ox0, oy0, ox1, oy1, R);
      }
      translate([0, 0, Z0 - 1]) linear_extrude(z_b - Z0 + 1) rbox(px0, py0, px1, py1, 1);
    }
    for (h = holes) translate([h[0], h[1], z_b - spacer - 0.01]) cylinder(d = 6, h = spacer + 0.02);
  }
  // screws from the back into the standoffs
  for (h = holes) translate([h[0], h[1], 0]) {
    translate([0, 0, z_b - spacer - 1]) cylinder(d = scr_d, h = spacer + back + 2);
    translate([0, 0, H - (csk_d - scr_d)/2]) cylinder(d1 = scr_d, d2 = csk_d, h = (csk_d - scr_d)/2 + 0.01);
  }
  // USB-C, side wall at x = px0
  for (y = usb_y) translate([ox0 - 1, y, z_pcb + 1.65]) rotate([0, 90, 0])
    linear_extrude(t + 2) offset(r = 2) offset(delta = -2) square([usb_h, usb_w], center = true);
  // TF card, top wall
  translate([tf_x - tf_w/2, py1 - 1, z_pcb - 0.4]) cube([tf_w, t + 2, 3.4]);
  // button holes
  for (x = btn_x) translate([x, py1 - 1, btn_z]) rotate([-90, 0, 0])
    linear_extrude(t + 2) offset(r = 1) offset(delta = -1) square([cap_w + 2*btn_fit, cap_h + 2*btn_fit], center = true);
  // 40-pin header, microphones, vents
  translate([hdr_c[0], hdr_c[1], z_b - 1]) linear_extrude(back + 2)
    offset(r = 1) offset(delta = -1) square(hdr_open, center = true);
  for (m = mics) translate([m[0], m[1], z_b - 1]) cylinder(d = 1.6, h = back + 2);
  for (x = vent_x) translate([x, 0, z_b - 1]) linear_extrude(back + 2)
    hull() { translate([0, vent_y[0]]) circle(d = 1.8); translate([0, vent_y[1]]) circle(d = 1.8); }
  translate([0, 0, H - inlay]) linear_extrude(inlay + 1) back_art("both");
  labels();
}
module back_inlay(cc) translate([0, 0, H - inlay]) linear_extrude(inlay) back_art(cc);

// one push button, base on the bed, cap pointing up (+z = outwards)
module button() {
  linear_extrude(base_t) offset(r = 1) offset(delta = -1) square([base_w, base_h], center = true);
  translate([0, 0, base_t - 0.01]) hull() {
    linear_extrude(t + cap_out - 0.4) offset(r = 1) offset(delta = -1) square([cap_w, cap_h], center = true);
    linear_extrude(t + cap_out) offset(r = 0.6) offset(delta = -1) square([cap_w, cap_h], center = true);
  }
}
module buttons_print() for (i = [0 : 2]) translate([20 + i * 10, oy1 + 8, 0]) button();
// buttons in place (for the assembly view)
module buttons_fitted() for (x = btn_x) translate([x, py1 - base_t, btn_z]) rotate([-90, 0, 0]) button();

// print orientation: back on the bed
module flip() translate([0, oy1 + oy0, H]) rotate([180, 0, 0]) children();

if (part == "all") { flip() shell(); buttons_print(); }
else if (part == "shell") flip() shell();
else if (part == "buttons") buttons_print();
else if (part == "all_white") flip() back_inlay("white");
else if (part == "all_orange") flip() back_inlay("orange");
else {
  color([0.12, 0.12, 0.13]) shell();
  color([0.3, 0.3, 0.32]) buttons_fitted();
  color("white") back_inlay("white");
  color([0.95, 0.55, 0.16]) back_inlay("orange");
  // glass, board, standoffs and header for reference
  color([0.05, 0.05, 0.08]) translate([glass_x0, glass_y0, 0]) cube([glass_l, glass_w, 1.1]);
  %translate([glass_x0 + 1, glass_y0 + 1, 1.1]) cube([glass_l - 2, glass_w - 2, stack - pcb_t - 1.1]);
  %translate([0, 0, z_pcb - pcb_t]) cube([pcb_l, pcb_w, pcb_t]);
  %for (h = holes) translate([h[0], h[1], z_pcb]) cylinder(d = 4.5, h = so_h);
  %translate([hdr_c[0] - 25.4, hdr_c[1] - 2.54, z_pcb]) cube([50.8, 5.08, 8.5]);
}
