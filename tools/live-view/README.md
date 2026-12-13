# Live view model

Makes `firmware/web/tower.glb`, the 3D model the stats page (`firmware/web/stats.htm`) shows live: the real parts
from the FreeCAD macros in their assembled positions, with the tap over the first glass plate.

```
freecadcmd tools/live-view/export_live.py     # coarse STLs + info.json in tools/live-view/meshes/
pip install trimesh fast-simplification numpy
python3 tools/live-view/make_glb.py           # packs and thins them into firmware/web/tower.glb (~620 kB)
```

Every part is one named node. The page colours them by name, turns the cup parts (`cup_*`, `logo_*`, `tower`, `tube`,
`tap`, `lever_badges`, `cover_*`, `goat_*`) to the tap position, colours `halo_ring` per vertex from the halo LEDs and
`logo_0..2` from the logo LEDs, and copies `glass` onto each plate. If a macro moves a height the page uses (halo,
tube floor, rim), update the `I` numbers at the top of the 3D script in `stats.htm` from `meshes/info.json`.
