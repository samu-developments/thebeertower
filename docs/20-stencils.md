# Spray stencils: CAPRA and GOAT

"CAPRA" on one side, "GOAT" on the other, spray painted through a printed stencil.

![All four styles](img/stencils/all_styles.jpg)

![Beer hall style, sprayed](img/stencils/beerhall_sprayed.jpg)

## Styles

| Style | Font (OFL, Google Fonts) | Look |
|---|---|---|
| `beerhall` | Pirata One | Blackletter, like an old beer-hall label (recommended) |
| `guild` | Germania One | Gothic slab |
| `saloon` | Alfa Slab One | Heavy slab serif |
| `military` | Stardos Stencil Bold | Serif crate stencil with its own bridges |

No plain sans-serif on purpose.

## How it is made

`tools/stencils/make_stencils.py` lays each word out from the font, scales it so CAPRA is 150 mm wide (GOAT gets the
same letter height), then cuts a bridge into every enclosed counter: it tries a strip up, down, left and right from
the counter, takes the shortest, and adds the opposite one too when it is less than 1.6x as long, so islands hang on
two bridges. Bridges are 5-5.5% of the letter height, never under 2.2 mm. The plate is the letters cut out of a
rounded rectangle with a 14 mm border, 1.0 mm thick so it bends a little round a curved part.

```
# fonts from github.com/google/fonts (ofl/pirataone, ofl/germaniaone, ofl/alfaslabone, ofl/stardosstencil)
pip install fonttools shapely trimesh manifold3d networkx lxml pillow
python3 tools/stencils/make_stencils.py <fonts dir> <out dir> [CAPRA width mm, default 150]
python3 tools/stencils/preview.py <fonts dir> <out dir>
```

Outputs are in the project files under `stencils/`: per style and word a `.3mf`/`.stl` plate and an `.svg` with cut
lines in mm. Thinnest plate bits: about 1.5 mm (the saloon A counter and the military font's own bridges); every
other style keeps 2 mm or more.

## Spraying

Print flat, 0.2 mm layers, 100% infill, no supports. Stick it down flat (low-tack spray adhesive or tape round the
edge), several light mist coats from 25-30 cm rather than one wet one, and lift it straight off while still tacky.
