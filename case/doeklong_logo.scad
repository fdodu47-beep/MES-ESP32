// DoeKlong logo – rounded square with four staggered bars (the bottom one is orange in colour) + wordmark.
// Same geometry as docs/doeklong-logo.svg and the boot screen of the firmware (main/panel_ui.c).
// The bars are left open, so an engraving shows the square with four raised bars.
//
// doeklong_icon(s):       2D icon, s x s mm, origin bottom-left
// doeklong_logo(width):   2D icon + "DoeKlong", scaled to the given width, origin bottom-left
// doeklong_logo_ratio:    height / width of doeklong_logo()
// For multi-colour prints the logo splits into two parts with the same placement:
// doeklong_logo_light(width): square (bars left open) + wordmark  – white on a black case
// doeklong_logo_accent(width): the bottom bar                      – orange

doeklong_font = "Liberation Sans:style=Bold";
doeklong_logo_ratio = 0.2212;

// bars in a 100 x 100 grid: [x, y from the top, length]; height 11
doeklong_bars = [[18, 18, 34], [18, 36, 48], [18, 54, 56], [18, 72, 64]];

module doeklong_icon(s = 10) scale(s / 100) difference() {
  offset(r = 20) offset(delta = -20) square(100);
  for (b = doeklong_bars) translate([b[0], 100 - b[1] - 11]) square([b[2], 11]);
}

doeklong_logo_units = 451.2;   // width of the logo in the 100-unit grid (icon + gap + wordmark)

module doeklong_logo_light(width = 40) scale(width / doeklong_logo_units) {
  doeklong_icon(100);
  translate([122, 27]) text("DoeKlong", size = 52, font = doeklong_font);
}
module doeklong_logo_accent(width = 40) scale(width / doeklong_logo_units) {
  b = doeklong_bars[3];
  translate([b[0], 100 - b[1] - 11]) square([b[2], 11]);
}
module doeklong_logo(width = 40) doeklong_logo_light(width);
