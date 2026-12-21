# Live view model

Makes `firmware/web/tower.glb`, the 3D model the stats page (`firmware/web/stats.htm`) shows live: the real parts
from the FreeCAD macros in their assembled positions, with the tap over the first glass plate.

```
freecadcmd tools/live-view/export_live.py     # coarse STLs + info.json in tools/live-view/meshes/
pip install trimesh fast-simplification numpy shapely mapbox_earcut
python3 tools/live-view/make_glb.py           # packs and thins them into firmware/web/tower.glb (~620 kB)
```

Every part is one named node. The page colours them by name, turns the cup parts (`cup_*`, `logo_*`, `tower`, `tube`,
`tap`, `lever_badges`, `cover_*`, `goat_*`) to the tap position, colours `halo_ring` per vertex from the halo LEDs and
`logo_0..2` from the logo LEDs, and copies `glass` onto each plate. If a macro moves a height the page uses (halo,
tube floor, rim), update the `I` numbers at the top of the 3D script in `stats.htm` from `meshes/info.json`.

The GOAT and CAPRA sprayed on the container come from `tower_text.py` (letters traced from
`docs/img/beer-tower-party.jpg`; the CAPRA side isn't in the photo, so its place and direction are a guess). The
colours are in `MAT` in `stats.htm`.

## goat.glb (the goat on top)

The top of the 3D tower is the original cap with the goat statue (disc, GOAT text and pedestal from
`beer_tower_badge.FCMacro`, front turned to the tap). The goat figure itself is a downloaded model whose licence
doesn't allow sharing, so it is NOT in the repo: make `goat.glb` from your own copy and upload it next to `stats.htm`.

```
freecadcmd beer_tower_badge.FCMacro                                     # out/statue_pedestal.stl
python3 tools/live-view/make_goat_glb.py FIGURE.stl /somewhere/goat.glb  # same placement as the print, ~350 kB
```

Without `goat.glb` the page shows the statue without the goat.

## three3d.js.gz

The 3D library for the page, served from the tower so the 3D view works with no internet (the page falls back to
cdn.jsdelivr.net when it's missing). It is three.js 0.160.0 with GLTFLoader, OrbitControls and toCreasedNormals in
one ES module:

```
npm i three@0.160.0 esbuild
printf "export * from 'three';\nexport { GLTFLoader } from 'three/examples/jsm/loaders/GLTFLoader.js';\nexport { OrbitControls } from 'three/examples/jsm/controls/OrbitControls.js';\nexport { toCreasedNormals } from 'three/examples/jsm/utils/BufferGeometryUtils.js';\n" > entry3d.js
npx esbuild entry3d.js --bundle --minify --format=esm --legal-comments=none --outfile=three3d.js
gzip -9 three3d.js    # -> firmware/web/three3d.js.gz (~186 kB)
```
