"""Make a pack of the models of the game for Blender: .glb files, the textures and one .blend file.

Usage:
  python -P tools/blender_pack.py --game <folder of the game> [--out blender] [--blender PATH] [--no-blend] [--preview]

The pack holds art of the original game, which belongs to Cryptic Sea. Its README.md says where each file comes from.

The game makes almost all of its models with code. So the tool builds tools/blender_pack/dump.c with the sources of the game, and that program
writes each model, each texture and the tables of the bones, the wheels and the items. This file turns the output into glTF 2.0, and
tools/blender_pack/blend.py makes the .blend file and compares the human in Blender with the human of the game.

The axes are the axes of the game: y is up and the front is -z. glTF has the same hand and the same up axis, so no vertex turns, and an
export from Blender with the default settings (+Y up) goes back to the axes of the game. In Blender z is up and the front is +y. One unit is
one meter. The game draws the front of a triangle clockwise and glTF counterclockwise, so two corners of each triangle trade places.
"""
import argparse
import gzip
import json
import math
import shutil
import struct
import subprocess
import sys
from pathlib import Path

import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
HERE = Path(__file__).resolve().parent / "blender_pack"
WORK = ROOT / "build" / "blender_pack"

# The bones in the order of the game. The left side has the smaller x. tools/skin_convert.py knows these names, and Blender mirrors them.
BONES = ["hips", "chest", "head", "upper_arm.L", "lower_arm.L", "hand.L", "upper_arm.R", "lower_arm.R", "hand.R",
         "upper_leg.L", "lower_leg.L", "foot.L", "upper_leg.R", "lower_leg.R", "foot.R"]
HEAD, FEET = 2, (11, 14)
HEAD_LIFT = 0.0625          # frame_list.c: the head and the hair sit this far above the middle of the head bone
GLASSES_DROP = -0.046875
TIP = {2: (0, 0.3125, 0), 5: (0, -0.125, 0), 8: (0, -0.125, 0), 11: (0, 0, -0.25), 14: (0, 0, -0.25)}   # the end of a bone with no child

VEHICLES = ["town", "town2", "metro", "limo", "turbo", "turbo_s", "beamer", "van", "minivan", "truck", "trailer", "helicopter", "train"]
PAINT_OF = {"town": "white", "town2": "black", "metro": "blue", "limo": "black", "turbo": "red", "turbo_s": "gold", "beamer": "silver",
            "van": "white", "minivan": "red", "truck": "blue", "trailer": "silver", "helicopter": "black", "train": "silver"}
WHEEL_RADIUS = 0.375        # frame_list.c: a wheel of another radius scales the model
ROTOR_HEIGHT = 1.5

ITEMS = ["ak47", "ak47_magazine", "m16", "m16_magazine", "magnum", "45_bullets", "mp5", "mp5_magazine", "uzi", "uzi_magazine", "9mm",
         "9mm_magazine", "bandage", "briefcase", "open_briefcase", "cash", "cash_2", "black_disk", "green_disk", "blue_disk", "white_disk",
         "gold_disk", "red_disk", "cell_phone", "key", "door", "newspaper"]
ITEM_TEXTURE = {"45_bullets": "plain_orange", "cash": "bill_5", "bandage": "concrete", "cell_phone": "half_grey", "key": "panel_0",
                "black_disk": "panel_0", "green_disk": "panel_1", "blue_disk": "panel_2", "white_disk": "panel_3", "gold_disk": "panel_4",
                "red_disk": "panel_5", "newspaper": None}   # frame_list.c, item_texture. The others have half_brown
BILLS = {1: "dollar", 5: "five", 10: "ten", 20: "twenty", 50: "fifty", 100: "hundred", 1000: "thousand"}
CHILD_DROP = -0.0625        # item_physics.c, item_follow: a magazine sits this far below the middle of its gun
BULLETS = ["ak47_bullet", "m16_bullet", "9mm_bullet", "magnum_bullet"]
WORLD = {"desk": ("city_1", "panel_0"), "elevator": ("city_2", "panel_0"), "elevator_door": ("city_3", "panel_0"),
         "computer": ("city_4", "computer"), "traffic_light_red": ("city_5", "traffic_light_red"),
         "traffic_light_yellow": ("city_5", "traffic_light_yellow"), "traffic_light_green": ("city_5", "traffic_light_green")}
COLORS = {"glass": (0.06, 0.07, 0.08, 0.35), "newspaper_blank": (0.8, 0.8, 0.78, 1.0), "unused_ak47": (0.25, 0.25, 0.25, 1.0)}


def fail(text):
    sys.exit(f"blender_pack: {text}")


# ---- the program that calls the code of the game ----

def newest(*folders):
    return max(p.stat().st_mtime for f in folders for p in f.rglob("*.[ch]"))


def run_dump(game, raw, pose):
    exe = WORK / "dump.exe"
    if not exe.exists() or exe.stat().st_mtime < newest(HERE, ROOT / "src" / "client" / "textures"):
        print("building the dump program (about 40 seconds)...", flush=True)
        done = subprocess.run(["cmd", "/c", str(HERE / "build.bat")], capture_output=True)
        if done.returncode != 0 or not exe.exists():
            sys.stderr.buffer.write(done.stdout[-3000:])
            fail("the build of tools/blender_pack/dump.c failed")
    shutil.rmtree(raw, ignore_errors=True)
    raw.mkdir(parents=True)
    pose_file = raw / "pose.txt"
    pose_file.write_text("\n".join(" ".join(f"{v:.9g}" for v in row) for row in pose), encoding="ascii")
    done = subprocess.run([str(exe), str(raw), str(pose_file)], cwd=game)
    if done.returncode != 0:
        fail(f"dump.exe ended with code {done.returncode}")
    return json.loads((raw / "dump.json").read_text(encoding="utf-8"))


# ---- the skeleton ----

# A step with the arms up, to compare Blender with the game: the turn of each bone from its parent, in degrees around x, y and z.
POSE = {"hips": (4, 12, 0), "chest": (-8, -14, 3), "head": (6, 22, -5), "upper_arm.L": (72, 0, -14), "lower_arm.L": (38, 0, 20),
        "hand.L": (15, 0, 0), "upper_arm.R": (-35, 0, 24), "lower_arm.R": (55, 10, 0), "hand.R": (0, 30, 0), "upper_leg.L": (-28, 0, -6),
        "lower_leg.L": (-22, 0, 0), "foot.L": (-12, 0, 0), "upper_leg.R": (42, 0, 7), "lower_leg.R": (-48, 0, 0), "foot.R": (10, 0, 0)}


def turn(degrees):
    x, y, z = (math.radians(a) for a in degrees)
    rx = np.array([[1, 0, 0], [0, math.cos(x), -math.sin(x)], [0, math.sin(x), math.cos(x)]])
    ry = np.array([[math.cos(y), 0, math.sin(y)], [0, 1, 0], [-math.sin(y), 0, math.cos(y)]])
    rz = np.array([[math.cos(z), -math.sin(z), 0], [math.sin(z), math.cos(z), 0], [0, 0, 1]])
    return rz @ ry @ rx


class Skeleton:
    """The rest pose: the middle of each bone (the place that the vertices use) and its joint (the place that it turns around)."""

    def __init__(self, table):
        rows = [table[str(b)] for b in range(len(BONES))]
        self.parent = [row["parent"] if b else -1 for b, row in enumerate(rows)]
        self.middle, self.joint = [], []
        for b, row in enumerate(rows):
            base = self.middle[self.parent[b]] if b else np.zeros(3)
            self.middle.append(base + np.array(row["pos"]))
            self.joint.append(base + np.array(row["joint"]))

    def tip(self, b):
        if b in TIP:
            return self.joint[b] + np.array(TIP[b])
        return self.joint[self.parent.index(b)]

    def frame(self, b):
        """The turn that puts the y axis along the bone, because Blender draws a bone along its y axis. Every bone is up, down or forward."""
        way = self.tip(b) - self.joint[b]
        if abs(way[2]) > 1e-6:
            return np.array([[1, 0, 0], [0, 0, 1], [0, -1, 0]], float), (-math.sqrt(0.5), 0.0, 0.0, math.sqrt(0.5))
        if way[1] < 0:
            return np.diag([1.0, -1.0, -1.0]), (1.0, 0.0, 0.0, 0.0)
        return np.eye(3), (0.0, 0.0, 0.0, 1.0)

    def pose(self, turns):
        """The world turn and the place of the middle of each bone, with every joint closed."""
        world, middle = [], []
        for b, name in enumerate(BONES):
            p = self.parent[b]
            world.append(turn(turns.get(name, (0, 0, 0))) if b == 0 else world[p] @ turn(turns.get(name, (0, 0, 0))))
            joint = self.joint[b] if b == 0 else middle[p] + world[p] @ (self.joint[b] - self.middle[p])
            middle.append(joint + world[b] @ (self.middle[b] - self.joint[b]))
        return world, middle


# The table of human_body.c is needed before the dump runs, for the pose that the dump draws. So the first run has no pose.
def pose_rows(skeleton, turns):
    world, middle = skeleton.pose(turns)
    return [list(middle[b]) + list(world[b].T.reshape(-1)) for b in range(len(BONES))]     # the rows of the game are the axes of the bone


# ---- the scene: meshes, materials and files ----

class Pack:
    def __init__(self, dump, raw, game, out):
        self.dump, self.game, self.out = dump, game, out
        self.skeleton = Skeleton(dump["bones"])
        self.meshes, self.files, self.textures = {}, {}, {}
        self.materials = {name: {"color": color} for name, color in COLORS.items()}
        (out / "textures").mkdir(parents=True)
        for name, info in dump["textures"].items():
            pixels = np.fromfile(raw / f"{name}.rgba", np.uint8).reshape(info["height"], info["width"], 4)
            self.add_texture(name.lower(), Image.fromarray(np.ascontiguousarray(pixels[::-1, :, :3])), info["repeat"], info["linear"])
        for value, word in BILLS.items():
            self.add_texture(f"bill_{value}", Image.open(game / "texture" / f"cash_{word}.png").convert("RGB"), 0, 1)

    def add_texture(self, name, image, repeat, linear):
        """The alpha of the textures of the game is the shine of the surface, not a hole, so the pictures have none."""
        image.save(self.out / "textures" / f"{name}.png")
        self.textures[name] = {"width": image.width, "height": image.height, "repeat": repeat, "linear": linear}
        self.materials[name] = {"texture": name}

    def add_mesh(self, name, corners, material, bones=None):
        """corners: 8 numbers for each corner, as the game draws them. bones: the bone of each corner."""
        c = np.array(corners, float).reshape(-1, 3, 8)
        texture = self.textures.get(self.materials[material].get("texture"))
        face = np.cross(c[:, 2, :3] - c[:, 0, :3], c[:, 1, :3] - c[:, 0, :3])
        face /= np.maximum(np.linalg.norm(face, axis=1, keepdims=True), 1e-12)
        normals = c[:, :, 5:8].copy()
        # The round guns leave the normals of the inner ends unset, so a normal that does not point out of its triangle is the flat one.
        bad = np.einsum("ijk,ik->ij", normals, face) <= 1e-6
        normals[bad] = np.repeat(face[:, None], 3, 1)[bad]
        normals /= np.linalg.norm(normals, axis=2, keepdims=True)
        uv = c[:, :, 3:5].copy()
        if texture and not texture["repeat"]:
            # A triangle of one color points at the edge of the picture. Half a pixel inside, it is the same color with any filter and wrap.
            single = np.ptp(uv, axis=1).max(axis=1) < 1e-6
            half = np.array([0.5 / texture["width"], 0.5 / texture["height"]])
            uv[single] = np.clip(uv[single], half, 1 - half)
        uv[:, :, 1] = 1 - uv[:, :, 1]
        order = [0, 2, 1]
        mesh = {"material": material, "pos": c[:, order, :3].reshape(-1, 3), "uv": uv[:, order].reshape(-1, 2),
                "normal": normals[:, order].reshape(-1, 3), "flat": bool(np.allclose(normals, face[:, None], atol=1e-3))}
        if bones is not None:
            mesh["bones"] = np.array(bones).reshape(-1, 3)[:, order].reshape(-1)
        self.meshes[name] = mesh
        return name

    def add_quads(self, name, quads, material):
        corners = [list(q[k]) + [0, 0, 0, 0, 0] for q in quads for k in (0, 1, 2, 0, 2, 3)]
        return self.add_mesh(name, corners, material)

    def add_file(self, folder, name, nodes, skinned=False, lift=0.0):
        self.files[f"{folder}/{name}"] = {"nodes": nodes, "skinned": skinned, "lift": lift}


def node(name, mesh=None, pos=(0, 0, 0), scale=1.0, half_turn=False, children=()):
    return {"name": name, "mesh": mesh, "pos": [float(v) for v in pos], "scale": scale, "half_turn": half_turn, "children": list(children)}


def add_humans(pack):
    dump, skeleton = pack.dump, pack.skeleton
    rest = np.array(dump["human_rest"]["vertices"]).reshape(-1, 3, 8)
    bones = np.array([c["bone"] for c in dump["human_corners"]]).reshape(-1, 3)
    hands = rest[:, :, 3].min(axis=1) > 0.5                  # the right half of the picture of a human is the skin
    looks = [n[len("outfit_"):] for n in pack.textures if n.startswith("outfit_")]

    def on_bone(model, bone, lift=0.0):
        corners = np.array(dump["models"][model]["vertices"]).reshape(-1, 3, 8)
        corners[:, :, :3] += skeleton.middle[bone] + np.array([0, lift, 0])
        return corners

    head = on_bone("head", HEAD, HEAD_LIFT)
    is_eye = head[:, :, 4].min(axis=1) > 0.75                # the eye is the top of the same half
    feet = [on_bone("foot", b) for b in FEET]

    def fixed(corners, bone):
        return np.full(corners.shape[0] * 3, bone)

    for look in looks:
        pack.add_mesh(f"outfit_{look}", rest[~hands], f"outfit_{look}", bones[~hands])
    for i in range(1, 9):
        pack.add_mesh(f"hands_{i}", rest[hands], f"skin_{i}", bones[hands])
        pack.add_mesh(f"head_{i}", head[~is_eye], f"skin_{i}", fixed(head[~is_eye], HEAD))
    for i in range(1, 4):
        pack.add_mesh(f"eyes_{i}", head[is_eye], f"eyes_{i}", fixed(head[is_eye], HEAD))
    hair, glasses = on_bone("hair", HEAD, HEAD_LIFT), on_bone("sunglasses", HEAD, HEAD_LIFT + GLASSES_DROP)
    for i in range(1, 5):
        pack.add_mesh(f"hair_{i}", hair, f"hair_{i}", fixed(hair, HEAD))
    pack.add_mesh("sunglasses", glasses, "panel_0", fixed(glasses, HEAD))
    pack.add_mesh("shoes", np.concatenate(feet), "half_brown", np.concatenate([fixed(f, b) for f, b in zip(feet, FEET)]))
    floor = -float(min(f[:, :, 1].min() for f in feet))
    for number, look in enumerate(looks):
        skin, eyes, hair_color = number * 3 % 8 + 1, number % 3 + 1, number % 4 + 1
        pack.add_file("human", f"human_{look}", [node("outfit", f"outfit_{look}"), node("hands", f"hands_{skin}"), node("head", f"head_{skin}"),
                      node("eyes", f"eyes_{eyes}"), node("hair", f"hair_{hair_color}"), node("shoes", "shoes")], skinned=True, lift=floor)
    pack.add_file("human", "sunglasses", [node("sunglasses", "sunglasses")], skinned=True, lift=floor)


def add_vehicles(pack):
    models = pack.dump["models"]
    for flat in ("", "_flat"):
        pack.add_mesh(f"wheel{flat}", models[f"wheel{flat}"]["vertices"], "grey_disc")
        pack.add_file("vehicles", f"wheel{flat}", [node(f"wheel{flat}", f"wheel{flat}")])
    pack.add_mesh("rotor_blade", models["rotor"]["vertices"], "grey_disc")
    for key, vehicle in pack.dump["vehicles"].items():
        name = VEHICLES[int(key)]
        pack.add_mesh(f"{name}_body", vehicle["vertices"], f"paint_{PAINT_OF[name]}")
        parts = [node(f"{name}_body", f"{name}_body")]
        if vehicle["windows"]:
            pack.add_quads(f"{name}_windows", vehicle["windows"], "glass")
            parts.append(node(f"{name}_windows", f"{name}_windows"))
        low = min(vehicle["vertices"][1::8])
        for number, wheel in enumerate(vehicle["wheels"]):
            x, _, z = wheel["pos"]
            axle = sorted({round(w["pos"][2], 4) for w in vehicle["wheels"]}).index(round(z, 4)) + 1
            parts.append(node(f"{name}_wheel_{axle}.{'L' if x < 0 else 'R'}", "wheel", wheel["pos"], wheel["radius"] / WHEEL_RADIUS))
            low = min(low, wheel["pos"][1] - wheel["radius"])
        if name == "helicopter":
            parts.append(node("helicopter_rotor", None, (0, ROTOR_HEIGHT, 0), children=[node("rotor_blade_1", "rotor_blade"),
                              node("rotor_blade_2", "rotor_blade", half_turn=True)]))
        pack.add_file("vehicles", name, [node(name, None, children=parts)], lift=-low)


def add_items(pack):
    items = pack.dump["items"]
    for key, item in items.items():
        name = ITEMS[int(key)]
        if name == "cash_2":
            continue
        texture = ITEM_TEXTURE.get(name, "half_brown")
        pack.add_mesh(name, item["vertices"], texture or "newspaper_blank")
    pack.add_mesh("cell_phone_black", items[str(ITEMS.index("cell_phone"))]["vertices"], "panel_0")
    for value in BILLS:
        pack.add_mesh(f"bill_{value}", items[str(ITEMS.index("cash_2"))]["vertices"], f"bill_{value}")
    for number, name in enumerate(BULLETS):
        pack.add_mesh(name, pack.dump["models"][f"bullet_{number}"]["vertices"], "plain_orange")
    pack.add_mesh("casing", pack.dump["models"]["casing_0"]["vertices"], "plain_orange")
    pack.add_mesh("debris", pack.dump["models"]["debris"]["vertices"], "plain_orange")
    pack.add_mesh("unused_ak47", read_old_csm(pack.game / "data" / "weapon" / "ak47.csm"), "unused_ak47")
    for name in [n for n in ITEMS if n != "cash_2"] + ["cell_phone_black"] + [f"bill_{v}" for v in BILLS] + BULLETS + ["casing", "debris",
                                                                                                             "unused_ak47"]:
        pack.add_file("items", name, [node(name, name)])
    # A gun with its magazine, and the points of the type of the gun.
    for key, item in items.items():
        name = ITEMS[int(key)]
        if not item["gun"]:
            continue
        magazine = next(ITEMS[int(k)] for k, other in items.items() if other["goes_in"][int(key)])
        pack.add_file("items", f"{name}_loaded", [node(f"{name}_gun", name, children=[node(f"{name}_magazine_in", magazine, (0, CHILD_DROP, 0)),
                      node(f"{name}_muzzle", None, item["muzzle"]), node(f"{name}_grip", None, item["grip"])])])


def add_world(pack):
    for name, (model, texture) in WORLD.items():
        pack.add_mesh(name, pack.dump["models"][model]["vertices"], texture)
        pack.add_file("world", name, [node(name, name)])


def read_old_csm(path):
    """The one model file of the original game (version 1). The game never loads it. It has no texture coordinates."""
    data = path.read_bytes()
    magic, version, verts, _, tris = struct.unpack_from("<4s4I", data)
    if magic != b"CSMo" or version != 1 or len(data) != 20 + (verts + tris) * 36:
        fail(f"{path} is not a model of version 1")
    words = np.frombuffer(data, "<f4", offset=20)
    pos, normal = words[:verts * 3].reshape(-1, 3), words[verts * 3:verts * 6].reshape(-1, 3)
    index = np.frombuffer(data, "<i4", tris * 3, 20 + verts * 36)
    if index.min() < 0 or index.max() >= verts:
        fail(f"{path}: an index is outside the vertices")
    return np.concatenate([pos[index], np.zeros((tris * 3, 2)), normal[index]], axis=1)


# ---- glTF ----

class Glb:
    """One .glb file. Vertices with the same numbers are one vertex."""

    def __init__(self, pack):
        self.pack, self.binary = pack, bytearray()
        self.doc = {"asset": {"version": "2.0", "generator": "OverRosa blender_pack"}, "scene": 0, "scenes": [{"nodes": []}], "nodes": [],
                    "meshes": [], "materials": [], "accessors": [], "bufferViews": [], "buffers": [{}]}
        self.known = {}

    def view(self, data, **extra):
        self.binary += b"\0" * (-len(self.binary) % 4)
        self.doc["bufferViews"].append({"buffer": 0, "byteOffset": len(self.binary), "byteLength": len(data), **extra})
        self.binary += data
        return len(self.doc["bufferViews"]) - 1

    def accessor(self, array, kind, component, **extra):
        target = {} if extra.pop("plain", False) else {"target": 34963 if kind == "SCALAR" else 34962}
        self.doc["accessors"].append({"bufferView": self.view(array.tobytes(), **target), "componentType": component, "count": len(array),
                                      "type": kind, **extra})
        return len(self.doc["accessors"]) - 1

    def once(self, table, name, make):
        if (table, name) not in self.known:
            entry = make()
            self.doc.setdefault(table, []).append(entry)
            self.known[table, name] = len(self.doc[table]) - 1
        return self.known[table, name]

    def texture(self, name):
        info = self.pack.textures[name]
        wrap, blend = 10497 if info["repeat"] else 33071, 9729 if info["linear"] else 9728
        data = (self.pack.out / "textures" / f"{name}.png").read_bytes()
        source = self.once("images", name, lambda: {"name": name, "mimeType": "image/png", "bufferView": self.view(data)})
        sampler = self.once("samplers", (wrap, blend), lambda: {"wrapS": wrap, "wrapT": wrap, "magFilter": blend, "minFilter": blend})
        return self.once("textures", name, lambda: {"source": source, "sampler": sampler})

    def material(self, name):
        info = self.pack.materials[name]
        surface = {"metallicFactor": 0.0, "roughnessFactor": 0.8}
        if "texture" in info:
            surface["baseColorTexture"] = {"index": self.texture(info["texture"])}
        else:
            surface["baseColorFactor"] = list(info["color"])
        entry = {"name": name, "pbrMetallicRoughness": surface}
        if info.get("color", (0, 0, 0, 1))[3] < 1:
            entry.update(alphaMode="BLEND", doubleSided=True)
        return self.once("materials", name, lambda: entry)

    def mesh(self, name):
        mesh = self.pack.meshes[name]
        columns = [mesh["pos"], mesh["normal"], mesh["uv"]] + ([mesh["bones"][:, None]] if "bones" in mesh else [])
        rows, index = np.unique(np.concatenate(columns, axis=1).astype("<f4"), axis=0, return_inverse=True)
        pos = rows[:, :3]
        parts = {"POSITION": self.accessor(pos, "VEC3", 5126, min=pos.min(0).tolist(), max=pos.max(0).tolist()),
                 "NORMAL": self.accessor(rows[:, 3:6], "VEC3", 5126)}
        if "texture" in self.pack.materials[mesh["material"]]:
            parts["TEXCOORD_0"] = self.accessor(rows[:, 6:8], "VEC2", 5126)
        if "bones" in mesh:
            joints = np.zeros((len(rows), 4), np.uint8)
            joints[:, 0] = rows[:, 8]
            weights = np.zeros((len(rows), 4), "<f4")
            weights[:, 0] = 1
            parts["JOINTS_0"] = self.accessor(joints, "VEC4", 5121)
            parts["WEIGHTS_0"] = self.accessor(weights, "VEC4", 5126)
        return {"name": name, "primitives": [{"attributes": parts, "indices": self.accessor(index.reshape(-1).astype("<u2"), "SCALAR", 5123),
                                              "material": self.material(mesh["material"])}]}

    def node(self, entry, skin=None):
        out = {"name": entry["name"]}
        number = len(self.doc["nodes"])
        self.doc["nodes"].append(out)
        if entry["mesh"]:
            out["mesh"] = self.once("meshes", entry["mesh"], lambda: self.mesh(entry["mesh"]))
        if skin is not None:
            out["skin"] = skin
        if any(entry["pos"]):
            out["translation"] = entry["pos"]
        if entry["half_turn"]:
            out["rotation"] = [0.0, 1.0, 0.0, 0.0]
        if entry["scale"] != 1.0:
            out["scale"] = [entry["scale"]] * 3
        if entry["children"]:
            out["children"] = [self.node(child) for child in entry["children"]]
        return number

    def armature(self):
        skeleton, first = self.pack.skeleton, len(self.doc["nodes"])
        inverse = np.zeros((len(BONES), 4, 4), "<f4")
        for b, name in enumerate(BONES):
            frame, quat = skeleton.frame(b)
            p = skeleton.parent[b]
            entry = {"name": name}
            if p < 0:
                place, local = skeleton.joint[b], frame
            else:
                above = skeleton.frame(p)[0]
                place, local = above.T @ (skeleton.joint[b] - skeleton.joint[p]), above.T @ frame
            entry["translation"] = [float(v) for v in place]
            entry["rotation"] = quaternion(local)
            children = [first + c for c in range(len(BONES)) if skeleton.parent[c] == b]
            if children:
                entry["children"] = children
            self.doc["nodes"].append(entry)
            inverse[b, :3, :3], inverse[b, :3, 3], inverse[b, 3, 3] = frame.T, -frame.T @ skeleton.joint[b], 1
        matrices = self.accessor(np.ascontiguousarray(inverse.transpose(0, 2, 1)), "MAT4", 5126, plain=True)
        self.doc["skins"] = [{"name": "rig", "joints": list(range(first, first + len(BONES))), "skeleton": first, "inverseBindMatrices": matrices}]
        return first

    def write(self, path, info):
        root = {"name": "rig" if info["skinned"] else path.stem, "children": []}
        if info["skinned"]:
            self.doc["nodes"].append(root)
            self.doc["scenes"][0]["nodes"] = [0]
            root["translation"] = [0.0, info["lift"], 0.0]
            root["children"].append(self.armature())
            root["children"] += [self.node(entry, skin=0) for entry in info["nodes"]]
        else:
            for entry in info["nodes"]:
                entry = dict(entry, pos=[entry["pos"][0], entry["pos"][1] + info["lift"], entry["pos"][2]])
                self.doc["scenes"][0]["nodes"].append(self.node(entry))
        self.binary += b"\0" * (-len(self.binary) % 4)
        self.doc["buffers"][0]["byteLength"] = len(self.binary)
        text = json.dumps(self.doc, separators=(",", ":")).encode()
        text += b" " * (-len(text) % 4)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(struct.pack("<4sII", b"glTF", 2, 28 + len(text) + len(self.binary)) + struct.pack("<I4s", len(text), b"JSON") + text +
                         struct.pack("<I4s", len(self.binary), b"BIN\0") + bytes(self.binary))


def quaternion(m):
    """The turn m as x, y, z, w. The frames of this file are quarter turns and half turns."""
    w = math.sqrt(max(0.0, 1 + m[0, 0] + m[1, 1] + m[2, 2])) / 2
    if w > 1e-6:
        return [float(v) for v in ((m[2, 1] - m[1, 2]) / (4 * w), (m[0, 2] - m[2, 0]) / (4 * w), (m[1, 0] - m[0, 1]) / (4 * w), w)]
    axis = np.sqrt(np.maximum(0, (np.diag(m) + 1) / 2))
    return [float(v) for v in axis] + [0.0]


# ---- the program ----

def scene_file(pack, path):
    """The same scene as JSON, for blend.py."""
    skeleton = pack.skeleton
    world, middle = skeleton.pose(POSE)
    posed = np.array(pack.dump["human_posed"]["vertices"]).reshape(-1, 8)[:, :3]
    extra = {"head": (HEAD, HEAD_LIFT), "hair": (HEAD, HEAD_LIFT)}
    in_game = {"body": posed.tolist()}
    for name, (bone, lift) in extra.items():     # the game draws these models at the place and the turn of the bone
        local = np.array(pack.dump["models"][name]["vertices"]).reshape(-1, 8)[:, :3] + np.array([0, lift, 0])
        in_game[name] = (local @ world[bone].T + middle[bone]).tolist()
    foot = np.array(pack.dump["models"]["foot"]["vertices"]).reshape(-1, 8)[:, :3]
    in_game["shoes"] = np.concatenate([foot @ world[b].T + middle[b] for b in FEET]).tolist()
    scene = {"textures": pack.textures, "materials": pack.materials, "files": pack.files,
             "meshes": {n: {k: v.tolist() if isinstance(v, np.ndarray) else v for k, v in m.items()} for n, m in pack.meshes.items()},
             "bones": [{"name": n, "parent": skeleton.parent[b], "head": skeleton.joint[b].tolist(), "tail": skeleton.tip(b).tolist(),
                        "pose": world[b].tolist()} for b, n in enumerate(BONES)], "posed": in_game}
    path.write_text(json.dumps(scene), encoding="utf-8")


def find_blender(given):
    if given:
        return given
    found = sorted(Path("C:/Program Files/Blender Foundation").glob("Blender */blender.exe"))
    return str(found[-1]) if found else shutil.which("blender")


def clean(out):
    """Delete an old pack. It deletes only what the tool writes, and it refuses a folder with anything else in it."""
    if not out.exists():
        return
    ours = {"glb", "textures", "sub_rosa.blend", "sub_rosa.blend1", "README.md", "preview"}
    names = {p.name for p in out.iterdir()}
    if names - ours or names and not (out / "glb").is_dir():
        fail(f"{out} has files that are not a pack. Give another folder")
    for name in ("glb", "textures", "preview"):
        shutil.rmtree(out / name, ignore_errors=True)
    for name in ("sub_rosa.blend", "sub_rosa.blend1", "README.md"):
        (out / name).unlink(missing_ok=True)


def check_paths(out):
    """A path of this PC can hold the name of the user. No file of the pack may have one."""
    words = {str(p).replace("\\", slash).lower().encode() for p in (Path.home(), out) for slash in ("\\", "/")}
    for path in sorted(p for p in out.rglob("*") if p.is_file()):
        data = path.read_bytes()
        if data.startswith(b"\x1f\x8b"):
            data = gzip.decompress(data)
        if any(word in data.lower() for word in words):
            fail(f"{path} has a path of this PC. Do not publish it")


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--game", required=True, type=Path, help="the folder of the original game")
    parser.add_argument("--out", default=ROOT / "blender", type=Path, help="the folder of the pack. The tool deletes the old pack in it")
    parser.add_argument("--blender", help="the path of blender.exe (default: the newest in Program Files)")
    parser.add_argument("--no-blend", action="store_true", help="write only the .glb files and the textures")
    parser.add_argument("--preview", action="store_true", help="also render pictures to the preview folder of the pack (about one minute)")
    args = parser.parse_args(argv)
    game, out = args.game.resolve(), args.out.resolve()
    if not (game / "texture" / "cash_dollar.png").exists():
        fail(f"{game} is not the folder of the game")
    clean(out)
    raw = WORK / "raw"
    still = [[0.0] * 3 + [1.0, 0, 0, 0, 1.0, 0, 0, 0, 1.0]] * len(BONES)
    skeleton = Skeleton(run_dump(game, raw, still)["bones"])
    dump = run_dump(game, raw, pose_rows(skeleton, POSE))
    pack = Pack(dump, raw, game, out)
    for add in (add_humans, add_vehicles, add_items, add_world):
        add(pack)
    for name, info in pack.files.items():
        Glb(pack).write(out / "glb" / f"{name}.glb", info)
    shutil.copyfile(HERE / "README.md", out / "README.md")
    print(f"{len(pack.files)} .glb files, {len(pack.textures)} textures: {out}", flush=True)
    if args.no_blend:
        return 0
    blender = find_blender(args.blender)
    if not blender:
        print("no Blender on this PC: the pack has no .blend file")
        return 0
    scene = WORK / "scene.json"
    scene_file(pack, scene)
    for preview in ([], [str(out / "preview")])[:1 + args.preview]:
        done = subprocess.run([blender, "-b", "--factory-startup", "--python-exit-code", "1", "-P", str(HERE / "blend.py"), "--", str(scene), str(out)]
                              + preview, capture_output=True, text=True, encoding="utf-8", errors="replace")
        for line in (done.stdout + done.stderr).splitlines():
            if line.startswith("PACK") or done.returncode != 0:
                print(line, flush=True)
        if done.returncode != 0:
            return done.returncode
    check_paths(out)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
