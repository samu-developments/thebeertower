"""Text -> shapely geometry (mm) from a TTF/OTF font, curves flattened."""
from fontTools.ttLib import TTFont
from fontTools.pens.basePen import BasePen
from shapely.geometry import Polygon, MultiPolygon
from shapely.ops import unary_union
from shapely import affinity


class _FlatPen(BasePen):
    def __init__(self, glyphset, steps=12):
        super().__init__(glyphset)
        self.contours, self.cur, self.steps = [], [], steps

    def _moveTo(self, p):
        self.cur = [p]

    def _lineTo(self, p):
        self.cur.append(p)

    def _curveToOne(self, p1, p2, p3):
        p0 = self.cur[-1]
        for i in range(1, self.steps + 1):
            t = i / self.steps
            u = 1 - t
            self.cur.append((u**3 * p0[0] + 3 * u * u * t * p1[0] + 3 * u * t * t * p2[0] + t**3 * p3[0],
                             u**3 * p0[1] + 3 * u * u * t * p1[1] + 3 * u * t * t * p2[1] + t**3 * p3[1]))

    def _qCurveToOne(self, p1, p2):
        p0 = self.cur[-1]
        for i in range(1, self.steps + 1):
            t = i / self.steps
            u = 1 - t
            self.cur.append((u * u * p0[0] + 2 * u * t * p1[0] + t * t * p2[0],
                             u * u * p0[1] + 2 * u * t * p1[1] + t * t * p2[1]))

    def _closePath(self):
        if len(self.cur) >= 3:
            self.contours.append(self.cur)
        self.cur = []

    _endPath = _closePath


def glyph_geom(font, ch):
    gs = font.getGlyphSet()
    name = font.getBestCmap()[ord(ch)]
    pen = _FlatPen(gs)
    gs[name].draw(pen)
    geom = Polygon()
    for c in pen.contours:  # even-odd fill
        p = Polygon(c).buffer(0)
        geom = geom.symmetric_difference(p)
    return geom.buffer(0), gs[name].width


def text_geom(path, text, tracking=0.0, kern=None):
    """Letters laid out on the baseline in font units; returns list of (letter geom)."""
    font = TTFont(path)
    x, out = 0.0, []
    upm = font["head"].unitsPerEm
    for i, ch in enumerate(text):
        g, adv = glyph_geom(font, ch)
        out.append(affinity.translate(g, x, 0))
        x += adv + tracking * upm
        if kern and i < len(text) - 1:
            x += kern.get(text[i:i + 2], 0) * upm
    return out, upm


def polys(g):
    if g.is_empty:
        return []
    if isinstance(g, Polygon):
        return [g]
    return [p for p in getattr(g, "geoms", []) if isinstance(p, Polygon)]
