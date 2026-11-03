/*
 * Beer tower glass pad - your own pad for the beer tower's glass plates.
 *
 * A thin round pad that lies in the pocket under the glass on each glass plate of the beer tower
 * (beer_tower_base.FCMacro, see docs/02-glass-plates.md). A 25 mm NFC sticker in its underside tells the reader
 * under the plate whose glass is being filled. Your logo and name are inlaid flush in the top face, since the
 * glass stands on it.
 *
 * CUSTOMISE
 *   Open this file in OpenSCAD and use Window > Customizer (or the Parametric Model Maker on MakerWorld, or the
 *   Thingiverse Customizer). Set your name, pick a logo ("goat", "none", or "svg" for your own logo: put an SVG
 *   file next to this file and type its name in logo_file), and the colours. A 4-6 letter name fits at the
 *   default size; a longer one is shrunk to keep 2 mm (fit_margin) clear of the edge, and the console says so.
 *   The colours only show in the preview: the slicer decides the real ones.
 *
 * EXPORT AND PRINT (0.2 mm layers; any PLA or PETG)
 *   - With an AMS or any multi-material printer (print_style = "inlay"): export one STL per colour, with part =
 *     "base", then "logo", then "text" (F6, then File > Export > STL each time). Load all three into the slicer
 *     together, answer "Yes" to "load as a single object with multiple parts", and give each part its filament.
 *     Print face DOWN (orientation = "face_down"): the inlay is the first two layers on the plate, so the face
 *     comes out as smooth (or textured) as the plate, and the sticker pocket ends up on top with nothing to
 *     bridge. Upright works too, but then the first layers bridge the 26 mm sticker pocket.
 *   - Single nozzle, no AMS (print_style = "swap"): a flush inlay can't be printed with one filament at a time,
 *     because the logo and the pad around it share the same layers. In this style the top 0.4 mm holds only the
 *     logo, the name and a thin rim round the edge (the glass stands on the rim), with nothing between them.
 *     Export part = "all" as one STL, print it face DOWN, and add a filament change (pause) at 0.4 mm: the first
 *     two layers in the logo colour, the rest in the base colour. Logo, name and rim then share a colour.
 *
 * FIT THE STICKER
 *   Use a round 25 mm NTAG213 or NTAG215 sticker. Wipe the pocket in the underside clean, peel the sticker and
 *   press it in flat, centred in the pocket. It sits flush or a hair below the surface, so the pad still lies
 *   flat. Hold the pad over the reader to check it reads before you hand it over.
 *
 * USE
 *   The pad drops into the round pocket under the glass, either way round. To take it out, put a fingertip in
 *   the notch on the outer side of the pocket: the notch goes down to the pocket floor and the pad's chamfered
 *   edges let your nail get under it.
 *
 * The goat is the beer tower's own goat head (GOAT_HALF, GOAT_EYE, GOAT_NOSTRIL in beer_tower_base.FCMacro).
 * Made for OpenSCAD 2021.01 and newer.
 */

/* [Name] */
// Your name (or nickname). Leave empty for no name.
name = "GOAT";
show_name = true;
// Letter height of the capitals, in mm
text_size = 8.5; // [4:0.5:16]
// Any font installed on your computer (Help > Font List in OpenSCAD)
font = "Liberation Sans:style=Bold";
// Extra space between the letters, in mm
letter_spacing = 0; // [0:0.1:2]

/* [Logo] */
// goat = the beer tower goat, svg = your own logo from logo_file, none = name only
logo = "goat"; // [goat, none, svg]
// Your own logo: an SVG file next to this .scad file, e.g. "mylogo.svg" (logo = svg). Filled shapes only.
logo_file = "";
// Logo height in mm (for an SVG logo: its height or width, see svg_fit)
logo_size = 24; // [8:0.5:50]
// Scale an SVG logo to logo_size by its height (tall or square logos) or its width (wide logos)
svg_fit = "height"; // [height, width]

/* [Layout] */
// Logo above the name, name above the logo, or both centred and placed with the offsets only
layout = "logo_above"; // [logo_above, name_above, custom]
// Space between logo and name, in mm
gap = 2.5; // [0:0.5:15]
// Move the logo (x, y in mm)
logo_offset = [0, 0];
// Move the name (x, y in mm)
text_offset = [0, 0];
// Turn the logo, in degrees
logo_rotation = 0; // [-180:5:180]
// Turn the name, in degrees
text_rotation = 0; // [-180:5:180]
// Shrink the logo or the name when it comes closer than fit_margin to the edge
auto_fit = true;
// Minimum space between logo or name and the edge of the pad, in mm
fit_margin = 2; // [0:0.5:6]

/* [Colours] */
// Colours for the preview only (names like "white" or hex like "#1A3826")
base_color = "#1A3826";
logo_color = "#F4EEDC";
text_color = "#FFFFFF";

/* [Export] */
// Which colour to export: one STL each for base, logo and text, or all in one (preview, or the swap style)
part = "all"; // [all, base, logo, text]
// face_down = ready to print with the face on the plate; upright = as it lies in the glass plate
orientation = "upright"; // [upright, face_down]
// inlay = flush inlay for multi-material printers; swap = one filament change at 0.4 mm on a single nozzle
print_style = "inlay"; // [inlay, swap]

/* [Pad] */
// Pad diameter. The pocket in the glass plate is 62.5; 61.7 leaves 0.4 all round
pad_d = 61.7; // [55:0.1:62.3]
// Pad thickness. Must match GLASS_PAD_T in beer_tower_base.FCMacro (1.6), so the glass stands at its height
pad_t = 1.6; // [1.2:0.2:3]
// Inlay depth (2 layers at 0.2)
inlay_depth = 0.4; // [0.2:0.2:0.8]
// Chamfer on the bottom edge (stops elephant foot, and lets a fingertip under the pad)
bottom_chamfer = 0.4; // [0:0.1:0.8]
// Chamfer on the top edge (a nail edge for lifting the pad out at the plate's notch)
top_chamfer = 0.4; // [0:0.1:0.8]
// Width of the rim round the edge in the swap style, which the glass stands on
swap_rim = 2.0; // [1:0.5:4]

/* [Sticker] */
// Pocket for a 25 mm round NTAG213/215 sticker in the underside
tag_d = 26; // [20:0.5:40]
tag_depth = 0.4; // [0.2:0.1:0.8]

/* [Hidden] */
$fn = 160;
eps = 0.01;

// ---------------------------------------------------------------------------------------------------------------
// The goat head, as in beer_tower_base.FCMacro: right half of a front-facing goat head in a 100-unit box
// (beard tip at y=0, horn tips at y=100), mirrored for the left half. Eyes and nostrils are holes.
// ---------------------------------------------------------------------------------------------------------------
GOAT_HALF = [[0, 70], [5, 75], [10, 84], [17, 93], [26, 99], [34, 100], [29, 94], [22, 86], [17, 76], [16, 70],
             [24, 70], [36, 68], [46, 62], [36, 58], [24, 58], [18, 55], [17, 46], [14, 36],
             [12, 28], [10, 22], [7, 19], [6, 12], [3, 4], [0, 0]];
GOAT_EYE = [[6, 48], [12, 51], [13, 47], [8, 45]];
GOAT_NOSTRIL = [[3, 24], [6, 26], [6, 23]];

function mirrored(pts) = [for (i = [len(pts) - 1:-1:0]) [-pts[i][0], pts[i][1]]];
function inner(pts) = [for (i = [1:len(pts) - 2]) pts[i]];
GOAT_OUTLINE = concat(GOAT_HALF, mirrored(inner(GOAT_HALF)));
// centred on the origin, horns toward +y, scaled to height h
function goat_pts(pts, h) = [for (p = pts) [p[0] * h / 100, (p[1] - 50) * h / 100]];

module goat2d(h) {
    difference() {
        polygon(goat_pts(GOAT_OUTLINE, h));
        for (hole = [GOAT_EYE, mirrored(GOAT_EYE), GOAT_NOSTRIL, mirrored(GOAT_NOSTRIL)])
            polygon(goat_pts(hole, h));
    }
}

// ---------------------------------------------------------------------------------------------------------------
// Fitting the name and logo inside the pad
// ---------------------------------------------------------------------------------------------------------------
// Approximate advance widths (per 1000 em) of Liberation Sans Bold, which has the same widths as Arial Bold. Used
// to estimate how wide the name is (OpenSCAD 2021 can't measure text); other fonts are about this wide too.
CHARS = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 .-'&!";
WIDTHS = [722, 722, 722, 722, 667, 611, 778, 722, 278, 556, 722, 611, 833, 722, 778, 667, 778, 722, 667, 611, 722,
          667, 944, 667, 667, 611, 556, 611, 556, 611, 556, 333, 611, 611, 278, 278, 556, 278, 889, 611, 611, 611,
          611, 389, 556, 333, 611, 556, 778, 556, 556, 500, 556, 556, 556, 556, 556, 556, 556, 556, 556, 556, 278,
          278, 333, 238, 722, 333];
EM = 1.36;                      // OpenSCAD's em for text(size = 1), measured on Liberation Sans Bold
function char_w(c) = let(i = search(c, CHARS)) len(i) > 0 && i[0] != [] ? WIDTHS[i[0]] : 778;
function sum(v, i = 0) = i >= len(v) ? 0 : v[i] + sum(v, i + 1);
function text_w(s, size) = len(s) == 0 ? 0
    : sum([for (i = [0:len(s) - 1]) char_w(s[i])]) / 1000 * EM * size + (len(s) - 1) * letter_spacing;

function rot(p, a) = [p[0] * cos(a) - p[1] * sin(a), p[0] * sin(a) + p[1] * cos(a)];
function reach(c, pts, f) = max([for (p = pts) norm(c + f * p)]);
// largest scale (up to 1) that keeps the points, scaled about c, within radius r
function fit(c, pts, r, lo = 0, hi = 1, n = 0) =
    reach(c, pts, 1) <= r ? 1
    : n >= 24 ? lo
    : let(m = (lo + hi) / 2) reach(c, pts, m) <= r ? fit(c, pts, r, m, hi, n + 1) : fit(c, pts, r, lo, m, n + 1);

has_text = show_name && len(name) > 0;
has_logo = logo == "goat" || (logo == "svg" && logo_file != "");
logo_h = has_logo ? logo_size : 0;
text_h = has_text ? text_size : 0;
stack_h = logo_h + text_h + (has_logo && has_text ? gap : 0);
logo_y = layout == "custom" ? 0 : layout == "logo_above" ? stack_h / 2 - logo_h / 2 : -stack_h / 2 + logo_h / 2;
text_y = layout == "custom" ? 0 : layout == "logo_above" ? -stack_h / 2 + text_h / 2 : stack_h / 2 - text_h / 2;
logo_c = [0, logo_y] + logo_offset;
text_c = [0, text_y] + text_offset;
fit_r = pad_d / 2 - fit_margin;

est_w = text_w(name, text_size);
text_box = [for (p = [[-est_w / 2, -text_size / 2], [est_w / 2, -text_size / 2], [est_w / 2, text_size / 2],
                      [-est_w / 2, text_size / 2]]) rot(p, text_rotation)];
logo_pts = logo == "goat" ? [for (p = goat_pts(GOAT_OUTLINE, logo_size)) rot(p, logo_rotation)]
         : [for (p = [[-1, -1], [1, -1], [1, 1], [-1, 1]]) rot(p * logo_size / 2, logo_rotation)];   // svg: a square guess
text_f = has_text && auto_fit ? fit(text_c, text_box, fit_r) : 1;
logo_f = has_logo && auto_fit ? fit(logo_c, logo_pts, fit_r) : 1;

if (has_text) {
    echo(str("Pad: name \"", name, "\" about ", round(est_w * text_f * 10) / 10, " x ", text_size * text_f, " mm",
             text_f < 1 ? str(", shrunk to ", round(text_f * 100), "% to stay ", fit_margin, " mm inside the edge") : ""));
    if (!auto_fit && reach(text_c, text_box, 1) > fit_r)
        echo(str("WARNING: the name reaches ", round(reach(text_c, text_box, 1) * 10) / 10,
                 " mm from the centre, past the ", fit_r, " mm limit. Make it smaller or turn on auto_fit."));
    if (text_f < 0.6) echo("WARNING: the name had to shrink a lot. Try a shorter name, a narrower font or name only.");
}
if (has_logo && logo_f < 1)
    echo(str("Pad: logo shrunk to ", round(logo_f * 100), "% to stay ", fit_margin, " mm inside the edge"));
if (logo == "svg" && logo_file == "") echo("WARNING: logo = svg but no logo_file given: no logo.");
if (logo == "svg" && logo_file != "")
    echo(str("Pad: an SVG logo is fitted as a ", logo_size, " mm square: check in the preview that it stays inside ",
             "the edge (anything past the top chamfer is cut off). For a wide logo set svg_fit = width."));

// ---------------------------------------------------------------------------------------------------------------
// Shapes
// ---------------------------------------------------------------------------------------------------------------
module logo2d() {
    if (has_logo)
        translate(logo_c) rotate(logo_rotation) scale(logo_f) {
            if (logo == "goat") goat2d(logo_size);
            else resize(svg_fit == "width" ? [logo_size, 0] : [0, logo_size], auto = true)
                     import(logo_file, center = true);
        }
}

module text2d() {
    if (has_text)
        translate(text_c) rotate(text_rotation) scale(text_f)
            text(name, size = text_size, font = font, halign = "center", valign = "center",
                 spacing = 1 + letter_spacing / text_size);
}

// what fits on the flat top face, inside the top chamfer
module on_face() {
    intersection() {
        circle(d = pad_d - 2 * top_chamfer - 0.4);
        children();
    }
}

module logo_face() { on_face() logo2d(); }
module text_face() { on_face() difference() { text2d(); logo2d(); } }

module disc() {
    r = pad_d / 2;
    rotate_extrude() polygon([[0, 0], [r - bottom_chamfer, 0], [r, bottom_chamfer], [r, pad_t - top_chamfer],
                              [r - top_chamfer, pad_t], [0, pad_t]]);
}

module tag_pocket() {
    translate([0, 0, -eps]) cylinder(d = tag_d, h = tag_depth + eps);
}

module top_layer(h) {
    translate([0, 0, pad_t - inlay_depth]) linear_extrude(h) children();
}

module base() {
    if (print_style == "swap")
        difference() {
            intersection() { disc(); cylinder(d = pad_d + 1, h = pad_t - inlay_depth); }
            tag_pocket();
        }
    else
        difference() {
            disc();
            top_layer(inlay_depth + 1) { logo_face(); text_face(); }
            tag_pocket();
        }
}

module logo_part() {
    top_layer(inlay_depth) logo_face();
}

module text_part() {
    top_layer(inlay_depth) text_face();
    if (print_style == "swap")   // the rim the glass stands on, printed with the name
        intersection() {
            disc();
            top_layer(inlay_depth) difference() { circle(d = pad_d + 1); circle(d = pad_d - 2 * swap_rim); }
        }
}

module placed() {
    if (orientation == "face_down") translate([0, 0, pad_t]) rotate([180, 0, 0]) children();
    else children();
}

placed() {
    if (part == "all" || part == "base") color(base_color) base();
    if (part == "all" || part == "logo") color(logo_color) logo_part();
    if (part == "all" || part == "text") color(text_color) text_part();
}
