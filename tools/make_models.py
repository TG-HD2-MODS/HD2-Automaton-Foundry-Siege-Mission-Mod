"""Writes the hazards' models and textures: models/wire.glb (one 4 m section of burning wire) and models/vent.glb (a furnace
vent). Everything is made here, from code. Needs numpy and Pillow: python3 tools/make_models.py

Game axes: +Y along the belt, +Z up, the ground at 0. The colours are the zones' rows in hellforge-data.json."""
import json, math, struct
from pathlib import Path
import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent.parent
STEEL, RUST, RED, EMBER, BLACK = range(5)
rng = np.random.default_rng(7)

class Mesh:
    """Flat-shaded faces, each turned to look away from a point inside its part."""
    def __init__(self): self.p, self.n, self.uv, self.t = [], [], [], []

    def face(self, points, zone, inside):
        points = [np.asarray(q, float) for q in points]
        n = np.cross(points[1] - points[0], points[2] - points[0])
        size = np.linalg.norm(n)
        if size < 1e-12: return
        n /= size
        if n @ (sum(points) / len(points) - np.asarray(inside, float)) < 0:
            points.reverse(); n = -n
        at = len(self.p)
        self.p += points; self.n += [n] * len(points); self.uv += [((zone + 0.5) / 8, 0.5)] * len(points)
        self.t += [(at, at + i, at + i + 1) for i in range(1, len(points) - 1)]

    def box(self, centre, half, zone, axes=np.eye(3)):
        c, a = np.asarray(centre, float), np.asarray(axes, float) * np.asarray(half, float)[:, None]
        for k in range(3):
            u, w = a[(k + 1) % 3], a[(k + 2) % 3]
            for s in (-1, 1):
                m = c + s * a[k]
                self.face([m - u - w, m + u - w, m + u + w, m - u + w], zone, c)

    def tube(self, path, radius, sides, zone, caps=True):
        path = np.asarray(path, float)
        rings = []
        for i, q in enumerate(path):
            along = path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)]
            along /= np.linalg.norm(along)
            side = np.cross(along, (0, 0, 1) if abs(along[2]) < 0.9 else (1, 0, 0)); side /= np.linalg.norm(side)
            up = np.cross(side, along)
            r = radius[i] if np.ndim(radius) else radius
            rings.append([q + r * (math.cos(2 * math.pi * k / sides) * side + math.sin(2 * math.pi * k / sides) * up) for k in range(sides)])
        for i in range(len(rings) - 1):
            for k in range(sides):
                j = (k + 1) % sides
                self.face([rings[i][k], rings[i][j], rings[i + 1][j], rings[i + 1][k]], zone, (path[i] + path[i + 1]) / 2)
        if caps:
            self.face(rings[0], zone, path[1]); self.face(rings[-1], zone, path[-2])

    def barb(self, at, along, size, zone):
        """A four-sided spike through the wire."""
        d = rng.normal(size=3); d -= along * (d @ along); d /= np.linalg.norm(d)
        w = np.cross(along, d) * size * 0.16
        a = along * size * 0.16
        for s in (-1, 1):
            tip, base = at + s * d * size, [at + w, at + a, at - w, at - a]
            for i in range(4): self.face([base[i], base[(i + 1) % 4], tip], zone, at)

    def write(self, path):
        P, N = np.array(self.p, np.float32), np.array(self.n, np.float32)
        turn = lambda a: np.stack([a[:, 0], a[:, 2], -a[:, 1]], 1).astype(np.float32)  # as Blender's exporter does
        T = np.array(self.t, np.uint32)
        a, b, c = (P[T[:, i]].astype(float) for i in range(3))
        assert (np.einsum("ij,ij->i", a, np.cross(b, c)).sum() / 6) > 0, "inside out"
        parts = [turn(P), turn(N), np.array(self.uv, np.float32), T.ravel()]
        views, blob = [], b""
        for i, x in enumerate(parts):
            views.append({"buffer": 0, "byteOffset": len(blob), "byteLength": x.nbytes, "target": 34963 if i == 3 else 34962})
            blob += x.tobytes()
        acc = [{"bufferView": i, "componentType": 5126, "count": len(P), "type": t} for i, t in enumerate(("VEC3", "VEC3", "VEC2"))]
        acc[0] |= {"min": parts[0].min(0).tolist(), "max": parts[0].max(0).tolist()}
        acc.append({"bufferView": 3, "componentType": 5125, "count": T.size, "type": "SCALAR"})
        doc = {"asset": {"version": "2.0", "generator": "make_models.py"}, "scene": 0, "scenes": [{"nodes": [0]}],
               "nodes": [{"name": "root", "children": [1]}, {"name": "body", "mesh": 0}], "materials": [{"name": "Hazard"}],
               "meshes": [{"name": "body", "primitives": [{"attributes": {"POSITION": 0, "NORMAL": 1, "TEXCOORD_0": 2}, "indices": 3, "material": 0}]}],
               "accessors": acc, "bufferViews": views, "buffers": [{"byteLength": len(blob)}]}
        text = json.dumps(doc, separators=(",", ":")).encode(); text += b" " * (-len(text) % 4)
        path.parent.mkdir(exist_ok=True)
        path.write_bytes(struct.pack("<III", 0x46546C67, 2, 28 + len(text) + len(blob)) + struct.pack("<II", len(text), 0x4E4F534A) + text +
                         struct.pack("<II", len(blob), 0x004E4942) + blob)
        print(f"{path.name}: {len(T)} triangles, {P.min(0).round(2)} to {P.max(0).round(2)} m")


def wire():
    m, length, loops, radius = Mesh(), 4.0, 11, 0.52
    # Two coils wound opposite ways, squashed a little by their own weight, with barbs.
    for way, zone, start in ((1, STEEL, 0.0), (-1, RUST, 1.1)):
        path, steps = [], loops * 18
        for i in range(steps + 1):
            u = i / steps
            a = start + way * 2 * math.pi * loops * u
            r = radius * (1 + 0.06 * math.sin(9.1 * u * way + start))
            path.append((r * math.cos(a), (u - 0.5) * (length + 0.3), 0.50 + 0.92 * r * math.sin(a)))
        m.tube(path, 0.013, 3, zone)
        path = np.array(path)
        for i in range(2, steps, 5):
            along = path[i + 1] - path[i]; m.barb(path[i], along / np.linalg.norm(along), 0.075, STEEL)
    # Crossed pickets every 2 m, so belts of any length look even, holding strands along the belt.
    for y in (-1.0, 1.0):
        for s in (-1, 1):
            lean = np.array([0.42 * s, 0, 1.0]); lean /= np.linalg.norm(lean)
            across = np.cross(lean, (0, 1, 0))
            m.box(np.array([-0.24 * s, y + 0.03 * s, 0.0]) + lean * 0.62, (0.035, 0.012, 0.72), RUST, np.array([across, (0, 1, 0), lean]))
        m.box((0, y, 0.58), (0.06, 0.06, 0.06), STEEL)
    for x, z in ((0.0, 0.60), (0.3, 1.02), (-0.3, 1.02)):
        m.tube([(x, y, z - 0.05 * math.cos(y * math.pi / 2) ** 2 * (abs(y) < 1)) for y in np.linspace(-2.05, 2.05, 13)], 0.010, 3, STEEL)
    # What burns: a fuel pipe along the ground with nozzles, fed from an Automaton tank.
    m.tube([(0, -2.05, 0.09), (0, 2.05, 0.09)], 0.045, 8, BLACK)
    for y in np.linspace(-1.6, 1.6, 5):
        m.tube([(0, y, 0.12), (0, y, 0.24), (0, y, 0.27)], [0.028, 0.028, 0.045], 6, STEEL)
        m.tube([(0, y, 0.272), (0, y, 0.285)], 0.034, 6, EMBER)
    m.tube([(0.34, -0.42, 0.16), (0.34, -0.36, 0.16), (0.34, 0.36, 0.16), (0.34, 0.42, 0.16)], [0.09, 0.15, 0.15, 0.09], 10, RED)
    for y in (-0.22, 0.22): m.tube([(0.34, y - 0.03, 0.16), (0.34, y + 0.03, 0.16)], 0.165, 10, BLACK)
    m.tube([(0.34, 0, 0.16), (0.0, 0, 0.09)], 0.03, 6, BLACK)
    m.write(HERE / "models" / "wire.glb")


def vent():
    m, sides = Mesh(), 8
    ring = lambda r, z, k: (r * math.cos(2 * math.pi * (k + 0.5) / sides), r * math.sin(2 * math.pi * (k + 0.5) / sides), z)
    # An eight-sided collar standing on the ground, sloped outside, with a bed of embers under the bars.
    for k in range(sides):
        mid = np.mean([ring(1.45, 0.15, k), ring(1.45, 0.15, k + 1)], 0)
        o0, o1, t0, t1, i0, i1, b0, b1 = (ring(r, z, j) for r, z in ((1.80, -0.30), (1.46, 0.36), (1.18, 0.36), (1.12, -0.30)) for j in (k, k + 1))
        m.face([o0, o1, t1, t0], STEEL, mid); m.face([t0, t1, i1, i0], BLACK, mid); m.face([i0, i1, b1, b0], RUST, mid)
        bolt = np.mean([ring(1.32, 0.36, k), ring(1.32, 0.36, k + 1)], 0)
        m.tube([bolt - (0, 0, 0.02), bolt + (0, 0, 0.035)], 0.06, 6, STEEL)
        # Red warning plates on every other side.
        if k % 2 == 0:
            slope = lambda z: 1.80 - 0.34 * (z + 0.30) / 0.66
            p = [np.array(ring(slope(z), z, k)) * (1 - w) + np.array(ring(slope(z), z, k + 1)) * w for z, w in ((0.08, 0.2), (0.08, 0.8), (0.28, 0.8), (0.28, 0.2))]
            out = np.cross(p[1] - p[0], p[3] - p[0]); out /= np.linalg.norm(out)
            m.face([q + out * 0.02 for q in p], RED, mid)
    m.face([ring(1.15, 0.10, k) for k in range(sides)], EMBER, (0, 0, -1))
    # The bars, with a cross member and a hub.
    for x in np.arange(-0.9, 0.91, 0.225):
        half = min(1.12, math.sqrt(max(1.17 ** 2 - x * x, 0.01)))
        m.box((x, 0, 0.26), (0.045, half, 0.045), BLACK)
    m.box((0, 0, 0.31), (1.14, 0.08, 0.03), STEEL)
    m.tube([(0, 0, 0.28), (0, 0, 0.37)], 0.2, 8, STEEL)
    m.write(HERE / "models" / "vent.glb")


def textures():
    """Eight swatches side by side: a zone each."""
    folder = HERE / "textures"; folder.mkdir(exist_ok=True)
    data = np.zeros((64, 64, 4), np.uint8); data[...] = (128, 128, 235, 150)
    for zone, rough in ((STEEL, 110), (RUST, 215), (RED, 150), (EMBER, 230), (BLACK, 190)): data[:, zone * 8:zone * 8 + 8, 3] = rough
    Image.fromarray(data).save(folder / "hazard_data.png")
    for layer in range(2):
        mask = np.zeros((64, 64, 4), np.uint8)
        for c in range(4):
            zone = layer * 4 + c
            mask[:, zone * 8:zone * 8 + 8, c] = 255
        Image.fromarray(mask).save(folder / f"hazard_zones_{layer}.png")


wire(); vent(); textures()
