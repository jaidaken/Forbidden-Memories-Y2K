#!/usr/bin/env python3
"""Makes scene.glb: an island in the sea with columns, rocks and palms, all of it worked out here, so the example has nothing of
the game's or of anybody else's in it. It is also what the port's live test and measurements use, with more triangles:

    python3 make_scene.py [scene.glb] [--triangles 3000] [--texture 64]

The units are the ones Blender exports: metres, y up, the front towards +z. A metre is 100 units of the duel's field, whose cards
stand on y 0 between -1.5 and 1.5 across and -2 and 2 deep."""
import argparse
import json
import math
import random
import struct
import zlib


def png(side, pixel, alpha=False):
    """A PNG of side x side whose pixels pixel(x, y) gives."""
    rows = b"".join(b"\0" + bytes(max(0, min(255, int(c))) for x in range(side) for c in pixel(x, y)) for y in range(side))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    head = struct.pack(">IIBBBBB", side, side, 8, 6 if alpha else 2, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", head) + chunk(b"IDAT", zlib.compress(rows, 9)) + chunk(b"IEND", b"")


def waves(side, seed, steps):
    """Smooth noise that repeats, 0 to 1."""
    rng = random.Random(seed)
    terms = [(rng.randint(-steps, steps), rng.randint(-steps, steps), rng.random() * 6.28) for _ in range(12)]

    def at(x, y):
        return 0.5 + sum(math.sin((a * x + b * y) * 6.2832 / side + c) for a, b, c in terms) / 24
    return at


def textures(side):
    sand, stone, sea = waves(side, 1, 9), waves(side, 2, 12), waves(side, 3, 6)
    grain = random.Random(4)

    def leaf(x, y):
        u, v = x / side, abs(y / side - 0.5) * 2
        there = v < 0.95 * math.sin(math.pi * min(u * 1.02, 1)) ** 0.6 and (v < 0.12 or (x * 3 + int(v * side)) % (side // 6) > side // 20)
        return 60 + 40 * u, 130 + 50 * u, 40, 255 if there else 0

    return [
        ("sand", png(side, lambda x, y: [c + 34 * (sand(x, y) - 0.5) + grain.randint(-6, 6) for c in (222, 200, 150)])),
        ("sea", png(side, lambda x, y: [c + s * (1 - abs(2 * sea(x, y) - 1)) ** 4 for c, s in ((30, 120), (110, 110), (150, 90))])),
        ("stone", png(side, lambda x, y: [c + 70 * (stone(x, y) - 0.5) + grain.randint(-5, 5) for c in (165, 160, 150)])),
        ("leaf", png(side, leaf, True)),
    ]


class Mesh:
    def __init__(self):
        self.places, self.uvs, self.colors, self.triangles = [], [], [], []

    def vertex(self, x, y, z, u, v, color=(1, 1, 1, 1)):
        self.places.append((x, y, z))
        self.uvs.append((u, v))
        self.colors.append(color)
        return len(self.places) - 1

    def grid(self, across, down, at):
        first = len(self.places)
        for j in range(down + 1):
            for i in range(across + 1):
                self.vertex(*at(i / across, j / down))
        for j in range(down):
            for i in range(across):
                a = first + j * (across + 1) + i
                b, c, d = a + 1, a + across + 1, a + across + 2
                self.triangles += [(a, c, b), (b, c, d)]


REACH = 14.0


def height(x, z):
    """The ground: flat where the cards are, a beach around it, islands far off."""
    r = math.hypot(x / 1.25, z)
    y = 0.0 if r < 2.9 else -1.1 * min(1, (r - 2.9) / 2.2)
    for ix, iz, size, top in ((-7, -7, 3.2, 2.6), (6, -9, 4, 3.4), (10, 2, 2.4, 1.6), (-10, 4, 2.2, 1.4), (1, -12, 2.5, 1.8)):
        d = math.hypot(x - ix, z - iz) / size
        if d < 1:
            y += top * (1 - d * d) ** 2 * (1 + 0.25 * math.sin(x * 3.1) * math.cos(z * 2.7))
    return y


def scene(triangles):
    """What is in it: (name, material, mesh, where it stands)."""
    rng = random.Random(7)
    side = max(8, int(math.sqrt(triangles * 0.42 / 2)))
    ground, sea = Mesh(), Mesh()

    def land(u, v):
        # Finer in the middle, where the player looks.
        x, z = (REACH * math.copysign(abs(2 * t - 1) ** 1.4, 2 * t - 1) for t in (u, v))
        y = height(x, z)
        green = max(0.0, min(1.0, (y - 0.25) * 2))
        return x, y, z, x / 1.5, z / 1.5, (1 - 0.65 * green, 1 - 0.25 * green, 1 - 0.7 * green, 1)

    def water(u, v):
        x, z = REACH * (2 * u - 1), REACH * (2 * v - 1)
        deep = max(0.0, min(1.0, -height(x, z) * 0.9))
        return x, -0.22 + 0.03 * math.sin(x * 2.3 + z) + 0.03 * math.cos(z * 1.9 - x), z, x / 2.5, z / 2.5, (1, 1, 1, 0.45 + 0.45 * deep)

    ground.grid(side, side, land)
    sea.grid(side, side, water)
    out = [("Island", 0, ground, (0, 0, 0)), ("Sea", 1, sea, (0, 0, 0))]
    column = Mesh()
    round_, rings = max(8, side // 4), max(4, side // 10)

    def shaft(u, v):
        angle, r = -u * 6.28318, 0.22 - 0.05 * v + (0.06 if v > 0.93 or v < 0.05 else 0)
        return r * math.cos(angle), 2.6 * v, r * math.sin(angle), u * 2, 4 - v * 4

    column.grid(round_, rings, shaft)
    for i, (x, z) in enumerate(((-2.1, 1.5), (2.1, 1.5), (-2.1, -1.9), (2.1, -1.9), (-0.95, 0.0), (2.3, -0.2))):
        out.append((f"Column {i}", 2, column, (x, 0, z)))
    rock = Mesh()

    def stone(u, v):
        a, b = -u * 6.28318, v * 3.14159
        r = 0.5 * (1 + 0.18 * math.sin(3 * a) * math.sin(2 * b) + 0.1 * math.cos(5 * b + 2 * a) * math.sin(b))
        return r * math.sin(b) * math.cos(a), r * math.cos(b) * 0.7, r * math.sin(b) * math.sin(a), u * 3, v * 2

    rock.grid(max(8, side // 4), max(6, side // 6), stone)
    for i in range(8):
        angle = i * 0.785 + rng.random() * 0.4
        x, z = 4.0 * math.cos(angle), 3.3 * math.sin(angle)
        out.append((f"Rock {i}", 2, rock, (x, height(x, z) + 0.1, z)))
    palm = Mesh()
    for i in range(7):  # the leaves, bent quads with an image that has holes
        angle, last = i * 0.8976, None
        for k in range(4):
            r, y = 0.32 * k, 0.18 * math.sin(k * 1.1) - 0.05 * k * k
            now = [palm.vertex(r * math.cos(angle) - s * 0.2 * math.sin(angle), y, r * math.sin(angle) + s * 0.2 * math.cos(angle), k / 3, 0.5 + s / 2)
                   for s in (-1, 1)]
            if last:
                palm.triangles += [(last[0], last[1], now[0]), (now[0], last[1], now[1])]
            last = now
    for i, (x, z) in enumerate(((-3.0, -0.6), (3.1, 0.6), (-6.4, -6.2), (6.2, -7.6), (-2.8, -2.3))):
        out.append((f"Palm {i}", 3, palm, (x, max(height(x, z), 0) + 1.5, z)))
        out.append((f"Trunk {i}", 2, column, (x, max(height(x, z), 0) - 1.1, z)))
    return out


def island(triangles, texture):
    images = textures(texture)
    materials = [{"name": name, "pbrMetallicRoughness": {"baseColorTexture": {"index": i}, "metallicFactor": 0}} for i, (name, _) in enumerate(images)]
    materials[1]["alphaMode"] = "BLEND"
    materials[3].update(alphaMode="MASK", doubleSided=True)
    return scene(triangles), materials, images


def write(path, objects, materials, images):
    """The .glb: `objects` as scene() gives them, glTF materials, and (name, PNG) of each image. How many triangles."""
    data, views, accessors = bytearray(), [], []

    def view(values):
        while len(data) % 4:
            data.append(0)
        views.append({"buffer": 0, "byteOffset": len(data), "byteLength": len(values)})
        data.extend(values)
        return len(views) - 1

    def accessor(kind, component, items, form, **more):
        flat = [v for item in items for v in item]
        accessors.append({"bufferView": view(struct.pack(f"<{len(flat)}{form}", *flat)), "componentType": component, "count": len(items) if kind != "SCALAR"
                          else len(flat), "type": kind, **more})
        return len(accessors) - 1

    meshes, nodes, known = [], [], {}
    for name, material, mesh, at in objects:
        if id(mesh) not in known:
            low, high = ([f(p[k] for p in mesh.places) for k in range(3)] for f in (min, max))
            attributes = {"POSITION": accessor("VEC3", 5126, mesh.places, "f", min=low, max=high), "TEXCOORD_0": accessor("VEC2", 5126, mesh.uvs, "f")}
            if any(c != (1, 1, 1, 1) for c in mesh.colors):
                attributes["COLOR_0"] = accessor("VEC4", 5121, [[int(c * 255 + 0.5) for c in color] for color in mesh.colors], "B", normalized=True)
            indices = accessor("SCALAR", 5125 if len(mesh.places) > 65535 else 5123, mesh.triangles, "I" if len(mesh.places) > 65535 else "H")
            known[id(mesh)] = (len(meshes), material)
            meshes.append({"name": name, "primitives": [{"attributes": attributes, "indices": indices, "material": material}]})
        nodes.append({"name": name, "mesh": known[id(mesh)][0], "translation": list(at)})
    document = {
        "asset": {"version": "2.0", "generator": "make_scene.py"}, "scene": 0, "scenes": [{"nodes": list(range(len(nodes)))}], "nodes": nodes, "meshes": meshes,
        "materials": materials, "textures": [{"source": i} for i in range(len(images))],
        "images": [{"name": name, "mimeType": "image/png", "bufferView": view(image)} for name, image in images],
        "accessors": accessors, "bufferViews": views, "buffers": [{"byteLength": (len(data) + 3) & ~3}]}
    while len(data) % 4:
        data.append(0)
    text = json.dumps(document, separators=(",", ":")).encode()
    text += b" " * (-len(text) % 4)
    with open(path, "wb") as file:
        file.write(struct.pack("<III", 0x46546C67, 2, 12 + 8 + len(text) + 8 + len(data)))
        file.write(struct.pack("<II", len(text), 0x4E4F534A) + text + struct.pack("<II", len(data), 0x004E4942) + data)
    return sum(len(mesh.triangles) for _, _, mesh, _ in objects)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("out", nargs="?", default="scene.glb")
    parser.add_argument("--triangles", type=int, default=3000, help="about so many")
    parser.add_argument("--texture", type=int, default=64, help="the side of its images")
    arguments = parser.parse_args()
    print(arguments.out, write(arguments.out, *island(arguments.triangles, arguments.texture)), "triangles")


if __name__ == "__main__":
    main()
