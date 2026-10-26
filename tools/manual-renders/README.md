# Assembly manual renders

Makes the pictures in [`docs/img/assembly`](../../docs/img/assembly) for the [assembly manual](../../docs/08-assembly.md).
`export.py` builds every part with `beer_tower_base.FCMacro` and adds simple stand-ins for the bought parts (screws,
inserts, washers, bearing, magnets, battery, ESP32, charger, switch, amp, speaker, LED ring, slip ring, cork), all in their
assembled positions. `render.html` shows them with three.js, and `shoot.js` saves each view with Playwright.

```
freecadcmd tools/manual-renders/export.py      # writes meshes/
cd tools/manual-renders
npm install                                    # three.js
node shoot.js                                  # all views, or e.g. `node shoot.js inserts plates`
```

Needs FreeCAD 1.0 or newer, Node, and Playwright with Chromium. The views, labels and exploded offsets are in
`scenes.js`; the wiring diagram is plain SVG in `wiring.html`. Run it again after changing parameters that move parts.
