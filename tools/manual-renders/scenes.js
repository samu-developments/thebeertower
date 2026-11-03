// Scene definitions for the assembly manual renders. World coordinates are the macro's (mm, Z up),
// with the tap over GAP_ANGLES[0] = 60 deg.
const G = 0x3c7a5a, W = 0xf2f2f2, CLR = 0x9fd3ea, HW = 0xe9ecec, BR = 0xd1a32a, ST = 0xa7b0ba, MAG = 0x7d7f90, HL = 0xe0662a;
const RED = 0xd23b2f, BLK = 0x262626, YEL = 0xe8c21c, BLU = 0x2f6fd0;

// wire meshes per run, from export.py (the macro's make_wiring()): {run: ["wire_<run>_<colour>", ...]}
const INFO = await (await fetch("meshes/info.json")).json();
const WC = { red: RED, black: BLK, yellow: YEL, blue: BLU, orange: 0xee7f1f, green: 0x2e9e57, white: 0xeeeeee };

const rad = d => d * Math.PI / 180;
const pol = (r, deg, z) => [r * Math.cos(rad(deg)), r * Math.sin(rad(deg)), z];
// camera at distance d from target, azimuth az (deg, from +X), elevation el (deg)
const cam = (at, d, az, el) => ({ at, cam: [at[0] + d * Math.cos(rad(el)) * Math.cos(rad(az)),
  at[1] + d * Math.cos(rad(el)) * Math.sin(rad(az)), at[2] + d * Math.sin(rad(el))] });
const P = (n, c, extra = {}) => ({ n, c, ...extra });
const off = (list, o, extra = {}) => list.map(p => ({ ...p, o: p.o ? p.o.map((v, i) => v + o[i]) : o, ...extra }));

const foot = () => [P("foot_body", G, { id: "foot" }), P("foot_inlay", W)];
const plates = () => [0, 1, 2].map(i => P(`glass_plate_${i}`, G));
const column = () => [P("column_body", G, { id: "col" })];
const cup = () => [P("cup_body", G, { id: "cup" }), P("cup_inlay", W), P("cup_glow", CLR),
  P("led_ring", 0x1a1a1a), P("led_chips", 0xfff6d0, { glow: 1 })];
const logoStrips = () => [P("logo_strips", 0xf2f2f2), P("logo_chips", 0xfff6d0, { glow: 1 })];
const haloStrip = () => [P("halo_strip", 0xf2f2f2), P("halo_chips", 0xfff6d0, { glow: 1 })];
const halo = () => [P("halo_ring", HW, { op: 0.55 }), P("magnets_halo", MAG, { metal: 1 }), ...haloStrip()];
const bearing = () => [P("bearing_inner", ST, { metal: 1 }), P("bearing_outer", 0xc3c9cf, { metal: 1 })];
const scale = () => [P("load_cells", 0xc9ced3, { metal: 1 }), P("cell_domes", ST, { metal: 1 }), P("hx711", 0xb8322a)];
const postElectronics = () => [
  P("battery_holder", BLK), P("cells", BLU), P("esp32_board", 0x1f3d7a), P("esp32_parts", 0xb8b8b8, { metal: 1 }),
  P("amp_board", 0x7a2f8f), P("amp_parts", 0x2f9d57), P("zip_ties", 0xf2f2ee), ...scale(),
];
const harness = () => [...["plug_speaker", "plug_mic", "plug_positions", "plug_halo", "plug_slip_ring"].map(n => P(n, 0x2b2b2b)),
  P("resistor", 0xd9c08c), P("capacitor", 0x1f3473)];
const wallElectronics = () => [P("charger_board", 0x2a5fb0), P("charger_usb", 0xc8c8c8, { metal: 1 }), P("switch", 0x3a3a3a),
  P("speaker", 0x3a3a3a, { metal: 1 }), P("mic", 0x1f6e3a)];

// wires: the exported meshes of the macro's runs, coloured by the colour in their name
const wires = (runs, extra = {}) => runs.flatMap(r => INFO.WIRES[r].map(n => P(n, WC[n.split("_").pop()], extra)));
const POST_RUNS = ["battery", "power", "amp", "speaker", "mic", "hx711", "load_cells", "positions", "halo_feed", "halo_lead",
  "slip_ring_lead"];
// cup frame (tap marker at 0) to world, with the cup turned upside down about X and lifted 70
const fpol = (r, cupDeg, z) => pol(r, -(cupDeg + 60), z);
const LBL1 = [
  { t: "open bottom of a light box:\nstick the strip on its back wall", p: fpol(66, 180, -80), dx: 10, dy: -150 },
  { t: "logo LED wires from the uplight\nring, in a groove in the underside", p: fpol(30, 90, -80), dx: 20, dy: 290 },
  { t: "groove links\nthe boxes", p: fpol(59.8, 240, -80), dx: 40, dy: -200 },
];
const LBL2 = [
  { t: "5 LEDs of a WS2812B strip\nbehind each logo", p: pol(61.9, 236, 187.5), dx: 40, dy: 210 },
  { t: "logos go through the green:\nwhite face, clear behind", p: pol(73.3, 252, 190), dx: -20, dy: -170 },
];
// halo close-up: export.py cuts column, halo and strip through the halo LED nearest the first detent magnet
// (HALO_SEC in info.json, 64.8 deg) and keeps a wedge on the higher-angle side; the camera looks at the cut face
// with the axis to the left
const HSEC = 64.8;
const halosec = (fov = 8) => ({ fov, ...cam(pol(69.5, HSEC, 142), 260, HSEC - 64, 12),
  parts: [P("column_body_sec", G), P("halo_ring_sec", HW), P("halo_strip_sec", 0x2b2b2b), P("halo_chips_sec", 0xfff6d0, { glow: 1 }),
          P("halo_light_sec", 0xffd04a, { op: 0.4, glow: 1 })] });
const HALOSEC_LBL = [
  { t: "LED strip: LEDs face out,\ntips on the outer wall", p: pol(71.0, HSEC, 141.0), dx: 30, dy: 170 },
  { t: "1.25 mm outer skin", p: pol(72.6, HSEC, 144), dx: 40, dy: -150 },
  { t: "light out through\nthe skin: a soft\nspot per LED", p: pol(75.0, HSEC, 141.5), dx: 20, dy: 110 },
  { t: "column top", p: pol(60, HSEC, 140), dx: -60, dy: 150 },
];

// drive (RC car) parts, only exported with DRIVE_ENABLED: the drive frame has the caster lobe on +X, turned by
// DRIVE_ROT; the table is at -GROUND_CLEARANCE
const DR = INFO.DRIVE_ROT ?? 240, GC = INFO.GROUND_CLEARANCE ?? 0;
const dp = (x, y, z) => [x * Math.cos(rad(DR)) - y * Math.sin(rad(DR)), x * Math.sin(rad(DR)) + y * Math.cos(rad(DR)), z];
const TABLE = 0xd9cdb8, TYRE = 0x2a2a2a, MOT = 0xcbb26a, PR = 0xee7f1f;
const driveHw = () => [P("drive_tyres", TYRE), P("drive_rims", 0xbfbfbf), P("drive_motors", MOT, { metal: 1 }),
  P("drive_m3", ST, { metal: 1 }), P("drive_caster", 0xb9bdc2, { metal: 1 }), P("drive_caster_ball", ST, { metal: 1 }),
  P("drive_cliff_heads", 0x1b1b22), P("drive_skid_pads", 0xe8e2cf), P("drive_skid_risers", 0x2f6b4a),
  P("drive_skid_screws", ST, { metal: 1 })];
const drivePrinted = () => [P("drive_pod_a", 0x4f8f6c), P("drive_pod_b", 0x4f8f6c), P("drive_caster_mount", 0x4f8f6c),
  P("drive_wheel_adapter", PR), P("drive_wheel_adapter_b", PR), P("drive_wheel_stub", PR), P("drive_wheel_stub_b", PR)];

export const SCENES = {
  // 0. Everything, exploded
  overview: {
    w: 1000, h: 1350, panels: [{
      ...cam([0, 0, 165], 1750, -60, 14), fov: 22,
      parts: [
        ...off(plates(), [0, 0, -70]),
        ...foot(), ...off(postElectronics(), [0, 0, 0]),
        ...off([...column(), ...wallElectronics()], [0, 0, 90]),
        ...off(halo(), [0, 0, 130]), ...off(bearing(), [0, 0, 165]), P("slip_ring", 0xc9a227, { o: [0, 0, 200], metal: 1 }),
        ...off(cup(), [0, 0, 200]),
      ],
      labels: [
        { t: "Glass plates ×3", p: pol(135, 300, -62), dx: 120, dy: 40 },
        { t: "Foot with LED post", p: [-100, 30, 20], dx: -110, dy: 10 },
        { t: "Battery and ESP32\non the post", p: [-20, -10, 80], dx: 230, dy: 20 },
        { t: "Column", p: [-60, -40, 180], dx: -150, dy: -10 },
        { t: "Halo ring", p: [-60, -40, 292], dx: -160, dy: 0 },
        { t: "Bearing", p: [-40, -30, 330], dx: -190, dy: 0 },
        { t: "Slip ring", p: [0, -10, 360], dx: 200, dy: 40 },
        { t: "Cup", p: [-62, -36, 400], dx: -160, dy: -10 },
      ],
    }],
  },

  // 1. Heat-set inserts
  inserts: {
    w: 1400, h: 1000, panels: [
      { rect: [0, 0, 700, 500], caption: "Foot, from below: 6× M5 (plate recesses)", ...cam([0, 0, 0], 470, -90, -62),
        parts: [...foot(), P("ins_m5_plates", HL, {})],
        labels: [{ t: "M5 insert", p: pol(63, 180, 9), dx: -40, dy: -70 }, { t: "M5 insert", p: pol(63, 300, 9), dx: 60, dy: 60 }] },
      { rect: [700, 0, 700, 500], caption: "Column, from below: 3× M5 (bolt bosses)", ...cam([0, 0, 40], 450, -90, -55),
        parts: [...column(), P("ins_m5_column", HL, {})],
        labels: [{ t: "M5 insert", p: pol(60, 0, 22.5), dx: 80, dy: 40 }] },
      { rect: [0, 500, 700, 500], caption: "Column, from above: 4× M3 (bearing inner ring)", ...cam([0, 0, 150], 330, -90, 58),
        parts: [...column(), P("ins_m3_column", HL, {})],
        labels: [{ t: "M3 insert", p: pol(31, 0, 155), dx: 120, dy: -60 }, { t: "halo groove", p: pol(66, 135, 155), dx: -60, dy: -70 }] },
      { rect: [700, 500, 700, 500], caption: "Cup, from below: 4× M3 (bearing outer ring)", ...cam([0, 0, 180], 330, -90, -58),
        parts: [...cup(), P("ins_m3_cup", HL, {})],
        labels: [{ t: "M3 insert", p: pol(44, 285, 165), dx: 90, dy: 60 }, { t: "access hole", p: pol(31, 240, 165), dx: -120, dy: 60 },
                 { t: "magnet pockets", p: pol(66.5, 180, 165), dx: -80, dy: -60 }] },
    ],
  },

  // 2. Magnets
  magnets: {
    w: 1400, h: 600, panels: [
      { rect: [0, 0, 700, 600], caption: "Halo: 3 magnets, same pole UP", ...cam([0, 0, 160], 380, -90, 60),
        parts: [P("halo_ring", HW, { op: 0.7 }), P("magnets_halo", HL, {})],
        labels: [{ t: "6×3 magnet\nall the same way up", p: pol(66.5, 300, 162), dx: 80, dy: 60 }] },
      { rect: [700, 0, 700, 600], caption: "Cup underside: 3 magnets, the OTHER pole down", ...cam([0, 0, 180], 520, -90, -58),
        parts: [...cup(), P("magnets_cup", HL, {}), P("magnet_marker", BLU, {})],
        labels: [{ t: "attracts the halo magnets\n(test before gluing)", p: pol(66.5, 300, 165), dx: 70, dy: 50 },
                 { t: "4th magnet: position marker,\nsouth face DOWN", p: pol(66.5, 48, 158), dx: -130, dy: 70 }] },
    ],
  },

  // 2b. Glass position switches in the halo
  positions: {
    w: 1400, h: 600, panels: [
      { rect: [0, 0, 470, 600], caption: "Halo underside: an A3144 in each pocket", ...cam([0, 0, 145], 420, -90, -62),
        parts: [P("halo_ring", HW, { op: 0.6 }), P("magnets_halo", MAG, { metal: 1 }), P("pos_switches", HL, {})],
        labels: [{ t: "switch flat, marked face up,\nlegs toward the middle", p: pol(66.5, 168, 147), dx: 40, dy: 70 },
                 { t: "detent magnet", p: pol(66.5, 300, 157), dx: 30, dy: -50 }] },
      { rect: [470, 0, 470, 600], caption: "Column top: leads in through the plate", ...cam([0, 0, 135], 400, -90, 62),
        parts: [...column(), P("pos_switches", HL, {})],
        labels: [{ t: "groove and hole\ninto the column", p: pol(58, 288, 140), dx: 40, dy: 110 },
                 { t: "switch", p: pol(66.5, 168, 148), dx: -40, dy: -40 }] },
      { rect: [940, 0, 460, 600], caption: "Section: tap at glass 1", fov: 22, ...cam([...pol(50, 48, 145)], 240, -42, 10),
        clip: { n: [-Math.sin(rad(48)), Math.cos(rad(48)), 0], d: 0 },
        parts: [...column().map(p => ({ ...p, clip: 1 })), P("halo_ring", HW, { op: 0.7, clip: 1 }), P("pos_switches", HL, {}),
                ...cup().map(p => ({ ...p, clip: 1 })), P("magnet_marker", BLU, {})],
        labels: [{ t: "marker magnet,\nsouth face down", p: pol(66.5, 48, 151.5), dx: -20, dy: -110 },
                 { t: "A3144, 1.4 mm under it", p: pol(66.5, 48, 147.8), dx: -190, dy: 40 },
                 { t: "leads to the ESP32", p: pol(57.5, 48, 133), dx: -130, dy: 130 }] },
    ],
  },

  // 2c. Halo light: 5 mm strip on its edge in a slot in the halo underside, LEDs facing out
  haloleds: {
    w: 1500, h: 650, panels: [
      { rect: [0, 0, 500, 650], caption: "Halo underside: strip on edge, LEDs out", ...cam([0, 0, 145], 420, -90, -62),
        parts: [P("halo_ring", HW, { op: 0.6 }), P("magnets_halo", MAG, { metal: 1 }), P("pos_switches", HL, {}), ...haloStrip()],
        labels: [{ t: "26 LEDs, 5 mm strip,\npushed into the slot", p: pol(71.3, 200, 141), dx: 90, dy: 60 },
                 { t: "ends meet at 90°:\nsolder the lead here", p: pol(71, 90, 141), dx: -60, dy: -60 },
                 { t: "switch pocket", p: pol(66.5, 288, 141), dx: 40, dy: -50 }] },
      { rect: [500, 0, 500, 650], caption: "Section through an LED", ...halosec(),
        labels: HALOSEC_LBL },
      { rect: [1000, 0, 500, 650], caption: "Lead into the column (halo see-through)", fov: 22, ...cam([...pol(64, 90, 138)], 230, 60, 48),
        parts: [P("column_body", G), ...haloStrip(), P("halo_ring", HW, { op: 0.3 }), ...wires(["halo_lead"])],
        labels: [{ t: "5 V, GND, data in", p: pol(70.5, 95, 141), dx: 70, dy: 40 },
                 { t: "data out, back down\nto the slip ring", p: pol(70.5, 85, 141), dx: -110, dy: -60 },
                 { t: "groove to the Ø5 hole", p: pol(60, 90, 138), dx: -90, dy: 80 }] },
    ],
  },

  // 3. Electronics on the post (column cut away)
  electronics: {
    w: 1400, h: 900, panels: [
      { rect: [0, 0, 700, 900], caption: "Back of the post (battery side)", ...cam([0, 0, 85], 470, 200, 14),
        clip: { n: [-Math.cos(rad(200)), -Math.sin(rad(200)), 0], d: 0 },
        parts: [...foot(), ...postElectronics(), P("column_body", G, { clip: 1 }),
                ...wires(["battery", "load_cells", "hx711", "slip_ring_lead"])],
        labels: [
          { t: "2× 18650 holder\n(parallel)", p: [-38, 0, 75], dx: -110, dy: 0 },
          { t: "zip ties through\nthe post slots", p: [-38.5, 0, 98.8], dx: -120, dy: -90 },
          { t: "battery leads to charger", p: [-20, 10, 110.5], dx: 120, dy: -50 },
        ] },
      { rect: [700, 0, 700, 900], caption: "Front of the post (ESP32, charger, switch)", ...cam([0, 0, 75], 380, 55, 14),
        clip: { n: [-Math.cos(rad(55)), -Math.sin(rad(55)), 0], d: 0 },
        parts: [...foot(), ...postElectronics(), ...wallElectronics(), P("column_body", G, { clip: 1 }),
                ...["plug_speaker", "plug_mic", "plug_halo"].map(n => P(n, 0x2b2b2b)),
                ...wires(["battery", "power", "slip_ring_lead", "speaker", "mic"])],
        labels: [
          { t: "Lolin S3 Pro (ESP32-S3)\non the post", p: [0, 19.5, 60], dx: 90, dy: 120 },
          { t: "MAX98357A amp,\non the charger side", p: [19, 0, 74], dx: -130, dy: -60 },
          { t: "USB-C charger, its socket\nin the column slot", p: [44, 0, 50], dx: -120, dy: 60 },
          { t: "toggle switch, beside the USB slot", p: pol(52, 25, 42), dx: -150, dy: 40 },
          { t: "INMP441 mic, over the\nhole in the column wall", p: pol(44, 120, 82), dx: -20, dy: -190 },
          { t: "slip ring wires\nleave the post here", p: [17, 0, 31], dx: -60, dy: 130 },
        ] },
    ],
  },

  // 4a. Load cells the column stands on
  scale: {
    w: 1400, h: 850, panels: [
      { rect: [0, 0, 700, 850], caption: "Three load cells on the foot (column off)", ...cam([0, 0, 28], 520, -35, 62),
        parts: [...foot(), ...scale(), P("m5_cells", HL), P("m5_column", ST, { metal: 1 })],
        labels: [
          { t: "load cell: fixed end on its pedestal,\n2× M5×12 from under the foot", p: pol(45, 0, 37), dx: 60, dy: -200 },
          { t: "M5×12 button head in the free end,\ndome up: the column stands on these", p: pol(47.6, 309.3, 40), dx: 40, dy: 170 },
          { t: "HX711 on the post", p: [0, -19, 45], dx: -150, dy: -120 },
          { t: "lift-stop bolts (from below)", p: pol(60, 240, 30), dx: 40, dy: 170 },
        ] },
      { rect: [700, 0, 700, 850], caption: "Section along a cell: the column rests on the dome", ...cam([...pol(44, 330, 30)], 260, 337.5, 12),
        clip: { n: [-Math.cos(rad(337.5)), -Math.sin(rad(337.5)), 0], d: 42 },
        parts: [P("foot_body", G, { clip: 1 }), P("column_body", G, { clip: 1 }), P("load_cells", 0xc9ced3, { metal: 1, clip: 1 }),
                P("cell_domes", ST, { metal: 1, clip: 1 })],
        labels: [
          { t: "dome in the cone seat\nof the column pad", p: pol(47.6, 309.3, 39.5), dx: -150, dy: -130 },
          { t: "load cell", p: pol(42, 337.5, 30), dx: 120, dy: 110 },
          { t: "fixed end on the pedestal,\nscrewed from below", p: pol(47.6, 5.7, 23), dx: -40, dy: -200 },
        ] },
    ],
  },

  // 4b. Speaker in the column wall
  speaker: {
    w: 1400, h: 800, panels: [
      { rect: [0, 0, 700, 800], caption: "Inside the column: speaker in its seat", ...cam([...pol(30, 300, 81)], 330, 120, 10),
        clip: { n: [Math.cos(rad(300)), Math.sin(rad(300)), 0], d: 0 },
        parts: [P("column_body", G, { clip: 1 }), P("speaker", 0x3a3a3a, { metal: 1 }), P("charger_board", 0x2a5fb0), P("charger_usb", 0xc8c8c8, { metal: 1 })],
        labels: [
          { t: "40 mm speaker, rim in the seat,\nhot glue round the edge", p: pol(30, 300, 92), dx: -80, dy: -150 },
          { t: "seat pad, its point up\n(prints without support)", p: pol(42, 300, 108), dx: 140, dy: -90 },
        ] },
      { rect: [700, 0, 700, 800], caption: "Outside: the grille faces the third glass plate", ...cam([...pol(80, 300, 50)], 650, 300, 22),
        parts: [...foot(), ...plates(), ...column()],
        labels: [{ t: "grille, 37 holes", p: pol(52, 300, 81), dx: 120, dy: -100 },
                 { t: "glass plate", p: pol(140, 300, 8), dx: 120, dy: 60 }] },
    ],
  },

  // 4. Column onto foot, then turn it over and bolt it
  column: {
    w: 1400, h: 950, panels: [
      { rect: [0, 0, 700, 950], caption: "Lower the column over the post", ...cam([0, 0, 120], 900, -50, 14),
        parts: [...foot(), ...postElectronics(), ...off([...column(), ...wallElectronics()], [0, 0, 110])],
        guides: [{ pts: [pol(100, 200, 260), pol(100, 200, 160)], arrow: 1 }],
        labels: [
          { t: "USB slot and switch over a lobe", p: pol(64, 0, 270), dx: 90, dy: -60 },
          { t: "connect the charger, switch and\nspeaker wires before it goes on", p: [45, 0, 160], dx: 90, dy: 40 },
          { t: "post with the electronics", p: [-30, 0, 90], dx: -90, dy: 60 },
        ] },
      { rect: [700, 0, 700, 950], caption: "Turn it over, lift-stop bolts from above", flip: 155,
        ...cam([0, 0, 120], 820, -60, 38),
        parts: [...foot(), ...column(), P("m5_column", HL, { o: [0, 0, 60] })],
        guides: [0, 120, 240].map(a => ({ raw: 1, pts: [[...pol(60, -a, 230)], [...pol(60, -a, 142)]], arrow: 1 })),
        labels: [
          { t: "3× M5×12 into the column inserts:\nin until they touch, then back out a turn", raw: 1, p: pol(60, -240, 222), dx: 80, dy: -50 },
          { t: "ballast pockets", p: pol(70, 0, 20), dx: 40, dy: 120 },
          { t: "plate recess (next step)", p: pol(95, 60, 8), dx: -60, dy: 150 },
          { t: "column top rests on the bench", raw: 1, p: [-70, 0, 5], dx: -60, dy: 50 },
        ] },
    ],
  },

  // 5. Glass plates, ballast, cork (still upside down)
  plates: {
    w: 1400, h: 950, panels: [
      { rect: [0, 0, 700, 950], caption: "Plates into the recesses, 2× M5×12 each", flip: 155, ...cam([0, 0, 150], 900, -60, 40),
        parts: [...foot(), ...column(), P("m5_column", ST, { metal: 1 }),
                ...off(plates(), [0, 0, 45]), P("m5_plates", HL, { o: [0, 0, 95] })],
        guides: [-11, 11].map(s => {
          const a = -180, x = 63 * Math.cos(rad(a)) - s * Math.sin(rad(a)), y = 63 * Math.sin(rad(a)) + s * Math.cos(rad(a));
          return { raw: 1, pts: [[x, y, 250], [x, y, 160]], arrow: 1 };
        }),
        labels: [
          { t: "glass plate (print 3)", raw: 1, p: pol(140, -300, 199), dx: -20, dy: 130 },
          { t: "M5×12 button heads", raw: 1, p: pol(63, -60, 248), dx: 70, dy: -40 },
        ] },
      { rect: [700, 0, 700, 950], caption: "Fill the pockets, then glue on the cork", flip: 155, ...cam([0, 0, 170], 980, -60, 40),
        parts: [...foot(), ...column(), ...plates(), P("m5_column", ST, { metal: 1 }), P("m5_plates", ST, { metal: 1 }),
                P("cork", 0xb98a55, { o: [0, 0, 120], op: 0.55 })],
        labels: [
          { t: "lead shot in every pocket\n(~1.5 kg in all)", p: pol(70, 0, 20), dx: 30, dy: 170 },
          { t: "2 mm cork, cut to the outline\nof foot + plates", raw: 1, p: [0, 0, 277], dx: 120, dy: -170 },
        ] },
    ],
  },

  // 6. Halo + bearing + cup (cup upside down on the bench)
  cupbearing: {
    w: 1400, h: 900, panels: [
      { rect: [0, 0, 560, 900], caption: "Glue the halo into the column groove", ...cam([0, 0, 150], 520, -70, 35),
        parts: [...column(), ...off(halo(), [0, 0, 40])],
        labels: [{ t: "halo ring (translucent white)", p: pol(70, 20, 200), dx: -30, dy: -130 },
                 { t: "magnets on top", p: pol(66.5, 300, 205), dx: 40, dy: 80 },
                 { t: "LED strip already in its slot,\nLEDs facing out", p: pol(71, 230, 182), dx: 40, dy: 230 },
                 { t: "glue into this groove", p: pol(66, 330, 155), dx: -60, dy: 150 }] },
      { rect: [560, 0, 840, 900], caption: "Cup upside down: slip ring, then bearing outer ring", fov: 26,
        ...cam([0, 0, -130], 820, -70, 40),
        parts: [
          ...off(cup(), [0, 0, 0]).map(p => ({ ...p, rx: 180, o: [0, 0, 70] })),
          P("slip_ring", 0xc9a227, { rx: 180, o: [0, 0, 110], metal: 1 }),
          P("slip_ring_key", HL, { rx: 180, o: [0, 0, 135] }),
          P("washer_outer", ST, { rx: 180, o: [0, 0, 120], metal: 1 }),
          P("bearing_outer", 0xc3c9cf, { rx: 180, o: [0, 0, 140], metal: 1 }),
          P("bearing_inner", ST, { rx: 180, o: [0, 0, 140], metal: 1 }),
          P("m3_outer", HL, { rx: 180, o: [0, 0, 170], metal: 1 }),
        ],
        labels: [
          { t: "cup, upside down", p: [-70, 0, -165], dx: -80, dy: 60 },
          { t: "slip ring flange in the\npocket under the floor", p: [12, 0, -55], dx: 200, dy: 140 },
          { t: "key glued on the rotor", p: [0, 0, -12], dx: 190, dy: 30 },
          { t: "M3 washer between\nring and cup", p: pol(44, 255, -46), dx: -150, dy: 50 },
          { t: "bearing", p: pol(50, 200, -26), dx: -130, dy: -20 },
          { t: "4× M3×10, heads on\nthe bearing side", p: pol(44, 75, 2), dx: 110, dy: -50 },
        ] },
    ],
  },

  // 7. Cup onto column, inner screws through the access hole
  cupon: {
    w: 1400, h: 900, panels: [
      { rect: [0, 0, 700, 900], caption: "Inner-ring screws through the access hole", ...cam([0, 0, 170], 520, -110, 55),
        parts: [...foot(), ...plates(), ...column(), ...halo(), ...bearing(), ...cup(), P("m3_inner", HL, {})],
        guides: [{ pts: [pol(31, 240, 300), pol(31, 240, 175)], arrow: 1 }],
        labels: [
          { t: "M3×10 + washer through the hole,\nturn the cup 90° for the next one", p: pol(31, 240, 290), dx: -40, dy: -40 },
          { t: "tap marker", p: pol(70, 60, 211), dx: 60, dy: -50 },
        ] },
      { rect: [700, 0, 700, 900], caption: "Section through the joint", ...cam([0, 0, 150], 400, -90, 8),
        clip: { n: [0, 1, 0], d: 0 },
        parts: [...column().map(p => ({ ...p, clip: 1 })), P("halo_ring", HW, { op: 0.6, clip: 1 }),
                P("bearing_inner", ST, { metal: 1, clip: 1 }), P("bearing_outer", 0xc3c9cf, { metal: 1, clip: 1 }),
                ...cup().map(p => ({ ...p, clip: 1 })), P("m3_inner", HL, { metal: 1, clip: 1 }), P("m3_outer", HL, { metal: 1, clip: 1 }),
                P("washer_inner", ST, { clip: 1 }), P("washer_outer", ST, { clip: 1 }),
                P("foot_body", G, { clip: 1 }),
                P("slip_ring", 0xc9a227, { metal: 1, clip: 1 }), P("slip_ring_key", HL, { clip: 1 })],
        labels: [
          { t: "inner ring → column", p: [31, 0, 157], dx: -60, dy: 140 },
          { t: "outer ring → cup", p: [-44, 0, 160], dx: -40, dy: -170 },
          { t: "slip ring", p: [0, 0, 146], dx: -120, dy: -60 },
          { t: "key in the post socket", p: [0, 0, 153], dx: -130, dy: 40 },
          { t: "uplight LED ring\nin the cup floor", p: [15, 0, 156.5], dx: 10, dy: -150 },
        ] },
    ],
  },

  // 8. Tower, sensor arm and wire route
  sensor: {
    w: 1400, h: 950, panels: [
      { rect: [0, 0, 760, 950], caption: "Sensor arm on the tower, wire into the cup", fov: 24, ...cam([50, 60, 230], 620, 15, 18),
        parts: [P("ghost_tower", 0x2f6b4a), P("ghost_tube", 0xbfbfbf, { op: 0.3 }), P("ghost_tap", 0x333333), P("ghost_badges", 0xf2f2f2), P("tap_sensor_arm", HL), ...cup(), ...halo(), ...column(),
                ...wires(["tap_sensor"])],
        labels: [
          { t: "sensor arm (VHB tape)\nSS49E in the tip", p: pol(90, 60, 266), dx: -170, dy: -40 },
          { t: "magnet on the lever back", p: pol(103, 60, 265), dx: 60, dy: -90 },
          { t: "wire down the tower\n(clear tape)", p: pol(70.6, 52, 240), dx: -150, dy: 60 },
          { t: "into the cup channel at the rim", p: pol(70.4, 38, 220), dx: 60, dy: 70 },
        ] },
      { rect: [760, 0, 640, 950], caption: "Cup channel, tower lifted out", ...cam([0, 0, 180], 520, -80, 62),
        clip: { n: [0, 0, -1], d: 204 },                   // the lead only up to the rim, the tower being out
        parts: [...cup(), ...halo(), ...column(), ...wires(["tap_sensor", "uplight_in"], { clip: 1 })],
        labels: [
          { t: "channel down the wall", p: pol(54, 38, 200), dx: -60, dy: -80 },
          { t: "across the floor to the\nhole above the slip ring", p: pol(20, 38, 172), dx: 20, dy: 200 },
          { t: "hot glue seals the hole", p: [0, 0, 172], dx: -150, dy: 80 },
        ] },
    ],
  },

  // 8b. Glowing logos: LED strip in each light box, fed through the slip ring
  glow: {
    w: 1500, h: 900, panels: [
      { rect: [0, 0, 560, 900], caption: "Cup upside down: a strip in each light box", fov: 24,
        ...cam([0, 0, -95], 700, -90, 70),
        parts: [...off([...cup(), ...logoStrips(), ...wires(["logo_leds"])], [0, 0, 0]).map(p => ({ ...p, rx: 180, o: [0, 0, 70] }))],
        labels: LBL1 },
      { rect: [560, 0, 470, 900], caption: "See-through: strip behind the logo", fov: 20, ...cam([0, 0, 186], 560, 240, 12),
        parts: [P("cup_body", G, { op: 0.28 }), P("cup_inlay", W), ...logoStrips(), ...halo(), ...column()],
        labels: LBL2 },
      { rect: [1030, 0, 470, 900], caption: "Lit (light boxes on)", fov: 20, ...cam([0, 0, 200], 620, 240, 10),
        parts: [P("cup_body", G), P("inlay_rest", W), P("logo_face", 0xfff1c8, { glow: 1 }), ...halo(), ...column(),
                P("ghost_tower", 0x2f6b4a), P("ghost_tube", 0xbfbfbf, { op: 0.25 })],
        labels: [] },
    ],
  },

  // Not in the manual: everything inside the base (OUT=<folder> node shoot.js internals xray)
  internals: {
    w: 1500, h: 1100, panels: [0, 1].map(i => {
      const az = [40, 215][i];
      return { rect: [750 * i, 0, 750, 1100], caption: ["Section: ESP32, amp, charger side", "Section: battery and HX711 side"][i],
        fov: 22, ...cam([0, 0, 106], 690, az, 12), clip: { n: [-Math.cos(rad(az)), -Math.sin(rad(az)), 0], d: 0 },
        parts: [...foot(), ...plates(), ...column(), ...halo(), ...bearing(), ...cup()].map(p => ({ ...p, clip: 1 }))
          .concat([...postElectronics(), ...wallElectronics(), ...harness(), P("slip_ring", 0xc9a227, { metal: 1 }),
                   P("pos_switches", HL), P("ballast", 0x707378, { clip: 1 }), P("m5_column", ST, { metal: 1 }),
                   P("m5_cells", ST, { metal: 1 }), ...wires([...POST_RUNS, "slip_ring_rotor", "uplight_in", "logo_leds"])]),
        labels: i ? [
          { t: "2× 18650", p: [-28.5, 10, 70], dx: -110, dy: -40 },
          { t: "HX711", p: [0, -20, 45], dx: 120, dy: 60 },
          { t: "load cell", p: pol(42, 255, 32), dx: -90, dy: 90 },
          { t: "speaker", p: pol(30, 300, 81), dx: 130, dy: -60 },
          { t: "lead shot", p: pol(36, 305, 10), dx: 90, dy: 50 },
        ] : [
          { t: "Lolin S3 Pro", p: [0, 21, 80], dx: -150, dy: -60 },
          { t: "amp", p: [22, 0, 74], dx: 120, dy: -40 },
          { t: "charger", p: [40, 0, 48.5], dx: 140, dy: 30 },
          { t: "slip ring", p: [0, 0, 142], dx: 120, dy: -80 },
          { t: "uplight ring", p: [0, 31.5, 154], dx: -120, dy: -70 },
          { t: "halo socket", p: pol(42, 95, 104), dx: -130, dy: 40 },
        ] };
    }),
  },
  xray: {
    w: 1100, h: 1300, panels: [{
      ...cam([0, 0, 95], 900, -60, 16), fov: 22,
      parts: [...foot(), ...plates(), ...column(), P("halo_ring", HW), P("cup_body", G), P("cup_inlay", W), P("cup_glow", CLR)]
        .map(p => ({ ...p, op: 0.13 }))
        .concat([...postElectronics(), ...wallElectronics(), ...harness(), ...bearing(), P("slip_ring", 0xc9a227, { metal: 1 }),
                 P("pos_switches", HL), P("magnets_halo", MAG, { metal: 1 }), P("magnets_cup", MAG, { metal: 1 }), ...haloStrip(),
                 P("led_ring", 0x1a1a1a), P("led_chips", 0xfff6d0, { glow: 1 }), ...logoStrips(),
                 ...wires([...POST_RUNS, "slip_ring_rotor", "uplight_in", "logo_leds"])]),
    }],
  },

  // 9. Finished
  final: {
    w: 1000, h: 1200, panels: [{
      ...cam([20, 20, 200], 1300, -55, 14), fov: 24,
      parts: [...foot(), ...plates(), ...column(), ...halo(), ...cup(), P("ghost_tower", 0x2f6b4a), P("ghost_tube", 0xbfbfbf, { op: 0.25 }), P("ghost_tap", 0x333333), P("ghost_badges", 0xf2f2f2),
              P("tap_sensor_arm", HL), P("ghost_glass", 0xe9c46a, { op: 0.5 })],
    }],
  },

  // Not in the manual: the RC drive (OUT=<folder> node shoot.js drive_under drive_section drive_whole skids_closeup)
  drive_under: {
    w: 1300, h: 1150, panels: [{
      ...cam([0, 0, -10], 820, DR + 200, -62), fov: 30,
      parts: [...foot(), ...plates(), P("cork", 0xb98a55, { op: 0.35 }), ...drivePrinted(), ...driveHw()],
      labels: [
        { t: "wheel pod a (N20 + LEGO 43.2 x 22)", p: dp(-44.5, 75, -15), dx: 150, dy: -40 },
        { t: "wheel pod b (mirror)", p: dp(-44.5, -75, -15), dx: -150, dy: 40 },
        { t: "ball caster on its spacer", p: dp(84, 0, -24), dx: 130, dy: 60 },
        { t: "cliff sensor heads", p: dp(108, 0, -22), dx: 120, dy: -60 },
        { t: "", p: dp(-55, 95, -22), dx: 60, dy: -100 },
        { t: "skid riser + felt pad\nunder each plate tip", p: pol(INFO.SKID_X ?? 167, 60, -24), dx: -120, dy: -60 },
        { t: "wire channels to the post", p: dp(-4, 60, 0), dx: -140, dy: 80 },
      ],
    }],
  },
  drive_section: {
    w: 1300, h: 900, panels: [{
      ...cam(dp(-44.5, 55, -2), 430, DR + 12, 12), fov: 30,
      parts: [P("foot_body_dsec", G), P("drive_pod_a_dsec", 0x4f8f6c), P("drive_wheel_adapter_dsec", PR),
        P("drive_wheel_stub_dsec", PR), P("drive_tyres_dsec", TYRE), P("drive_rims_dsec", 0xbfbfbf),
        P("drive_motors_dsec", MOT, { metal: 1 }), P("drive_m3_dsec", ST, { metal: 1 }), P("ballast_dsec", 0x707378),
        P("drive_cliff_heads_dsec", 0x1b1b22), P("drive_table", TABLE)],
      labels: [
        { t: "N20 gear motor (zip tie round the bay)", p: dp(-44.5, 35, -4), dx: -60, dy: 170 },
        { t: "printed adapter: D hole -> cross axle", p: dp(-44.5, 60, -4), dx: -120, dy: -170 },
        { t: "outer stub in the cheek bushing", p: dp(-44.5, 90, -4), dx: 90, dy: -160 },
        { t: "wheel well, 3 mm under the seat floor", p: dp(-44.5, 75, 19.5), dx: 60, dy: -120 },
        { t: `foot bottom: ${GC.toFixed(1)} mm above the table`, p: dp(-44.5, 20, 0), dx: 60, dy: -150 },
        { t: "cliff head, 3 mm above the table", p: dp(-55, 95, -22), dx: 120, dy: 40 },
      ],
    }],
  },
  drive_whole: {
    w: 1000, h: 1200, panels: [{
      ...cam([0, 0, 215], 1900, -55, 6), fov: 24,
      parts: [...foot(), ...plates(), ...column(), ...halo(), ...cup(), P("ghost_tower", 0x2f6b4a),
        P("ghost_tube", 0xbfbfbf, { op: 0.25 }), P("ghost_tap", 0x333333), P("ghost_badges", 0xf2f2f2),
        P("tap_sensor_arm", HL), P("ghost_glass", 0xe9c46a, { op: 0.5 }), ...drivePrinted(), ...driveHw(),
        P("drive_table", TABLE)],
    }],
  },
  skids_closeup: {
    w: 1200, h: 900, panels: [{
      // camera eye 0.75 mm above the table, so the pad gap shows against the sky
      ...cam(pol(INFO.SKID_X ?? 167, 60, -GC + 12), 140, 60 + 80, -Math.asin(11.25 / 140) * 180 / Math.PI), fov: 16,
      parts: [...foot(), ...plates(), ...drivePrinted(), ...driveHw(), P("drive_table", TABLE)],
      labels: [
        { t: "glass plate tip (flat underneath)", p: pol(176, 60, -1), dx: 80, dy: 90 },
        { t: "skid riser: M3x10 into an insert in the plate", p: pol((INFO.SKID_X ?? 167) - 8, 60, -12), dx: -120, dy: -120 },
        { t: "felt pad: 1.5 mm gap to the table on wheels", p: pol(INFO.SKID_X ?? 167, 60, -GC + 1.5), dx: -150, dy: 150 },
        { t: "table", p: pol(140, 75, -GC), dx: 150, dy: 160 },
      ],
    }],
  },
};
