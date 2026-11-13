# Assembly manual renders

Makes the pictures in [`docs/img/assembly`](../../docs/img/assembly) for the [assembly manual](../../docs/08-assembly.md).
`export.py` builds every part with `beer_tower_base.FCMacro`, with the stand-ins for the bought parts and the wiring
from its `make_hardware()` and `make_wiring()`: the same shapes as in the model's Hardware and Wiring groups, all in
their assembled positions. `render.html` shows them with three.js, and `shoot.js` saves each view with Playwright.

```
freecadcmd tools/manual-renders/export.py      # writes meshes/
cd tools/manual-renders
npm install                                    # three.js
node shoot.js                                  # all views, or e.g. `node shoot.js inserts plates`
```

Needs FreeCAD 1.0 or newer, Node, and Playwright with Chromium. The views, labels and exploded offsets are in
`scenes.js`. The wires are meshes too, one per run and colour (`wire_<run>_<colour>`, listed in `meshes/info.json`),
so change a route in the macro, not here. The wiring diagram is plain SVG in `wiring.html`. Run it again after
changing parameters that move parts.

Two more views, not in the manual, show everything inside the base: `OUT=<folder> node shoot.js internals xray`
(`OUT` sets where the pictures go).

A 3-second silent promo video (1920x1080, 30 fps): the tower swings into the first tap position, pours a glass, the beer in the tube flashes from below, and the
halo, uplight and logo LEDs run colour effects. After `export.py`, run `node promo.js [out.mp4]` (needs ffmpeg), or
`node promo.js --still 1.5 frame.png` for one frame. The scene and timing are in `promo.html`.
