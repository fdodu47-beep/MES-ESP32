// MES mini – minimal case for the bare ESP32-S3-DevKitC-1 (no display, no encoders) – DoeKlong
// The board stands on its soldered pin headers in two slotted rails, the USB-C ports face one end.
// The lid slides in from the antenna end (dovetail, no screws, no metal near the antenna) and clicks in place:
// a sprung tongue at its end has a small bump that drops into a notch in the end wall. Push the tongue end down
// a little with a thumbnail and slide the lid out to open.
// Colours: black case, white lettering and logo square, orange bottom bar (inlays 0.6 mm deep in the lid).
// Parts: part = "base" | "lid" (black) | "lid_white" | "lid_orange" |
//               "all" (black: base + lid) | "all_white" | "all_orange" | "assembly"
// Load the files of one set (e.g. all + all_white + all_orange) together as ONE object with several parts and
// give each part its filament; they share the same origin.

part = "assembly";

/* [Board, ESP32-S3 N16R8 board with two USB-C: 63.3 x 28 mm (maker), 28.1 measured] */
pcb_l = 63.3;   pcb_w = 28.1;  pcb_t = 1.6;
row   = 25.4;           // distance between the two pin rows (centre to centre)
hdr_h = 2.5;            // plastic of the pin header below the board
pin_h = 6.5;            // free height for the pins below the plastic
top_h = 4.0;            // tallest part on top of the board (module, USB-C, ~3.5 mm) + air; whole module with pins 12.5 mm

/* [Case] */
t   = 2.4;   // side walls
te  = 2.4;   // end walls
f   = 2.0;   // floor
lid = 2.0;   // lid thickness
g   = 0.3;   // clearance around the board
gl  = 0.2;   // lid clearance
d   = 1.2;   // dovetail depth
R   = 2;     // outer corner radius
usb_gap = 1.0;            // room for the USB-C sockets that stick out over the board edge
usb_w = 23; usb_h = 7.5;  // opening for both USB-C plugs
/* [Lid snap: a sprung tongue at the antenna end of the lid clicks into a notch in the end wall] */
snap_l = 9;     // tongue length
snap_w = 10;    // tongue width
snap_s = 0.6;   // width of the two slits beside the tongue
snap_h = 0.45;  // height of the bump under the tongue (more = holds tighter)

include <doeklong_logo.scad>

$fn = 48;
Wi = pcb_w + 2*g;                 // inner width
Wo = Wi + 2*t;
y0 = te + usb_gap;                // board starts here
y1 = y0 + pcb_l;                  // board ends here
Lo = y1 + g + te;                 // outer length
zb = f + pin_h + hdr_h;           // underside of the board
zl = zb + pcb_t + top_h;          // underside of the lid
H  = zl + lid;                    // total height

module rrect(w, l, r) offset(r = r) offset(delta = -r) translate([-w/2, 0]) square([w, l]);
// dovetail cross-section (x, z), wide at the bottom
module dove(w0, h) polygon([[-w0/2, 0], [w0/2, 0], [w0/2 - h, h], [-w0/2 + h, h]]);

module base() difference() {
  union() {
    difference() {
      linear_extrude(H) rrect(Wo, Lo, R);
      translate([0, te, f]) linear_extrude(H) rrect(Wi, Lo - 2*te, 0.6);
    }
    // two slotted rails that carry the board on its pin headers
    for (s = [-1, 1]) translate([s * row/2 - 2.4, y0 + 2, 0]) cube([4.8, pcb_l - 4, f + pin_h]);
  }
  // slots for the pins
  for (s = [-1, 1]) translate([s * row/2 - 0.8, y0, f]) cube([1.6, pcb_l, pin_h + 1]);
  // dovetail groove for the lid, open at the antenna end
  translate([0, te, zl]) rotate([-90, 0, 0]) mirror([0, 1, 0]) linear_extrude(Lo) dove(Wi + 2*d, lid);
  translate([-Wi/2, Lo - te - 1, zl]) cube([Wi, te + 2, lid + 1]);
  // notch for the snap bump in the top of the end wall
  translate([0, Lo - te/2, zl + 1.0 - snap_h - 0.1]) rotate([0, 90, 0]) cylinder(r = 1.0, h = snap_w - 2, center = true);
  // USB-C opening
  translate([0, -1, zb + pcb_t + 1.6]) rotate([-90, 0, 0])
    linear_extrude(te + 2) offset(r = 2) offset(delta = -2) square([usb_w, usb_h], center = true);
  // ventilation slots in the floor
  for (x = [-5, 0, 5]) translate([x, y0 + 10, -1]) linear_extrude(f + 2) offset(r = 1) square([0.1, pcb_l - 20]);
}

inlay = 0.6;   // depth of the coloured inlays

// 2D artwork on the lid, c = "white" | "orange" | "both"
module lid_art(c = "both") translate([0, (Lo - te) / 2 - 4]) rotate(90) {   // 4 mm towards USB: room for the snap
  if (c != "orange") {
    translate([-23, 0.2]) doeklong_logo_light(46);
    translate([0, -7.2]) text("MES", size = 6, font = "Liberation Sans:style=Bold", halign = "center");
  }
  if (c != "white") translate([-23, 0.2]) doeklong_logo_accent(46);
}
module lid_inlay(c) translate([0, 0, lid - inlay]) linear_extrude(inlay) lid_art(c);

Ll = Lo - te - gl;   // lid length; the lid's y = Ll end is the antenna end
module lid() {
  difference() {
    rotate([90, 0, 0]) mirror([0, 0, 1]) linear_extrude(Ll) dove(Wi + 2*d - 2*gl, lid);
    translate([0, 0, lid - inlay]) linear_extrude(inlay + 1) lid_art("both");
    // two slits free the tongue, so it can spring up while the lid slides over the end wall
    for (s = [-1, 1]) translate([s * (snap_w + snap_s) / 2 - snap_s / 2, Ll - snap_l, -1]) cube([snap_s, snap_l + 1, lid + 2]);
  }
  // bump under the tip of the tongue, sits in the notch of the end wall when the lid is closed
  intersection() {
    translate([0, Ll - te/2, 0.9 - snap_h]) rotate([0, 90, 0]) cylinder(r = 0.9, h = snap_w - 3, center = true);
    translate([-snap_w, Ll - te, -snap_h]) cube([2 * snap_w, te, snap_h]);
  }
}

// The lid is printed upside down: the top with the inlays lies on the plate (clean face, colours in the first
// layers) and the snap bump points up, so it needs no support.
module flip() translate([0, 0, lid]) rotate([0, 180, 0]) children();

if (part == "base") base();
else if (part == "lid") flip() lid();
else if (part == "lid_white") flip() lid_inlay("white");
else if (part == "lid_orange") flip() lid_inlay("orange");
else if (part == "all") { base(); translate([Wo + 8, 0, 0]) flip() lid(); }
else if (part == "all_white") translate([Wo + 8, 0, 0]) flip() lid_inlay("white");
else if (part == "all_orange") translate([Wo + 8, 0, 0]) flip() lid_inlay("orange");
else {
  color([0.12, 0.12, 0.13]) base();
  translate([0, te + gl, zl]) {
    color([0.12, 0.12, 0.13]) lid();
    color("white") lid_inlay("white");
    color([0.95, 0.55, 0.16]) lid_inlay("orange");
  }
}
