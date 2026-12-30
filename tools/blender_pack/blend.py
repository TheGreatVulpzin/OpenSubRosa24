"""The Blender side of tools/blender_pack.py. It makes sub_rosa.blend and checks the human against the game. It also renders pictures.

Usage: blender -b --factory-startup -P blend.py -- <scene.json> <pack folder> [preview folder]

With a preview folder it only renders pictures of the .blend file that is there.

It works with Blender 2.83 and later. The lines that start with PACK are the report of the tool.
"""
import gzip
import json
import math
import os
import re
import sys

import bpy
from mathutils import Matrix, Vector
from mathutils.kdtree import KDTree

TOLERANCE = 1e-4        # meters
GAME_TO_BLENDER = Matrix(((1, 0, 0), (0, 0, -1), (0, 1, 0)))        # y up and the front at -z become z up and the front at +y
SHOWN = {"Outfit goldmen", "Skin 1", "Eyes 1", "Hair 2", "Shoes"}   # the parts of the human that the file shows when it opens
ROWS = {"items": (6, 1.0, 3.0), "world": (1, 6.0, -14.0)}


def place(point):
    return GAME_TO_BLENDER @ Vector(point)


def fail(text):
    print("PACK FAILED: " + text)
    sys.exit(1)


def empty_file():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.view_settings.view_transform = "Standard"     # the colors of the pictures, with no film look
    scene.unit_settings.system = "METRIC"
    scene.world = bpy.data.worlds.new("world")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value = (0.75, 0.8, 0.9, 1)
    scene.world.node_tree.nodes["Background"].inputs[1].default_value = 0.6
    return scene


# ---- the .blend file ----

def make_materials(data, folder):
    materials = {}
    for name, info in data["materials"].items():
        material = bpy.data.materials.new(name)
        material.use_nodes = True
        material.use_fake_user = True       # a paint or a skin that no object uses stays in the file
        nodes, links = material.node_tree.nodes, material.node_tree.links
        surface = nodes["Principled BSDF"]
        surface.inputs["Roughness"].default_value = 0.8
        for socket in ("Specular", "Specular IOR Level"):
            if socket in surface.inputs:
                surface.inputs[socket].default_value = 0.2
        if "texture" in info:
            image = bpy.data.images.load("//textures/" + info["texture"] + ".png")
            texture = data["textures"][info["texture"]]
            node = nodes.new("ShaderNodeTexImage")
            node.image = image
            node.location = (-320, 280)
            node.interpolation = "Linear" if texture["linear"] else "Closest"
            node.extension = "REPEAT" if texture["repeat"] else "EXTEND"
            links.new(node.outputs["Color"], surface.inputs["Base Color"])
        else:
            surface.inputs["Base Color"].default_value = info["color"]
            material.diffuse_color = info["color"]
            if info["color"][3] < 1:
                surface.inputs["Alpha"].default_value = info["color"][3]
                if hasattr(material, "blend_method"):
                    material.blend_method = "BLEND"
        materials[name] = material
    return materials


def make_mesh(name, info, materials):
    """The corners at one place, with the same bone, become one vertex. So the model is easy to edit."""
    bones = info.get("bones") or [0] * len(info["pos"])
    index, points, owner, corners = {}, [], [], []
    for pos, bone in zip(info["pos"], bones):
        key = (tuple(round(v, 5) for v in pos), bone)
        if key not in index:
            index[key] = len(points)
            points.append(place(pos))
            owner.append(bone)
        corners.append(index[key])
    faces, kept = [], []
    seen = set()
    for i in range(0, len(corners), 3):
        face = tuple(corners[i:i + 3])
        # Blender refuses two faces with the same three vertices. A two sided part keeps its second side with vertices of its own.
        if len(set(face)) < 3:
            continue
        if frozenset(face) in seen:
            twin = []
            for v in face:
                points.append(points[v])
                owner.append(owner[v])
                twin.append(len(points) - 1)
            face = tuple(twin)
        seen.add(frozenset(face))
        faces.append(face)
        kept.append(i)
    mesh = bpy.data.meshes.new(name)
    mesh.from_pydata(points, [], faces)
    mesh.materials.append(materials[info["material"]])
    layer = mesh.uv_layers.new(name="UVMap")
    for number, first in enumerate(kept):
        for k in range(3):
            u, v = info["uv"][first + k]
            layer.data[number * 3 + k].uv = (u, 1 - v)
    if not info["flat"]:
        mesh.polygons.foreach_set("use_smooth", [True] * len(faces))
        if hasattr(mesh, "use_auto_smooth"):
            mesh.use_auto_smooth = True
        mesh.normals_split_custom_set([place(info["normal"][first + k]) for first in kept for k in range(3)])
    mesh.update()
    return mesh, owner


def make_rig(data, collection, lift):
    armature = bpy.data.armatures.new("rig")
    rig = bpy.data.objects.new("rig", armature)
    collection.objects.link(rig)
    bpy.context.view_layer.objects.active = rig
    bpy.ops.object.mode_set(mode="EDIT")
    for bone in data["bones"]:
        edit = armature.edit_bones.new(bone["name"])
        edit.head, edit.tail = place(bone["head"]), place(bone["tail"])
        edit.align_roll(Vector((0, 0, 1)) if abs(edit.vector.normalized().z) < 0.5 else Vector((0, -1, 0)))
        if bone["parent"] >= 0:
            edit.parent = armature.edit_bones[data["bones"][bone["parent"]]["name"]]
    bpy.ops.object.mode_set(mode="OBJECT")
    rig.show_in_front = True
    armature.display_type = "STICK"
    rig.location.z = lift
    return rig


def bind(obj, owner, rig, data):
    for number, bone in enumerate(data["bones"]):
        vertices = [i for i, b in enumerate(owner) if b == number]
        if vertices:
            obj.vertex_groups.new(name=bone["name"]).add(vertices, 1.0, "REPLACE")
    obj.parent = rig
    modifier = obj.modifiers.new("rig", "ARMATURE")
    modifier.object = rig


def make_human(data, meshes, top):
    lift = data["files"]["human/sunglasses"]["lift"]
    rig = make_rig(data, top, lift)
    groups = {}
    for name in data["meshes"]:
        word, _, rest = name.partition("_")
        group = {"outfit": ("Outfits", "Outfit " + rest.replace("_", " ")), "hands": ("Skins", "Skin " + rest), "head": ("Skins", "Skin " + rest),
                 "eyes": ("Eyes", "Eyes " + rest), "hair": ("Hair", "Hair " + rest), "sunglasses": (None, "Sunglasses"),
                 "shoes": (None, "Shoes")}.get(word)
        if group is None or "bones" not in data["meshes"][name]:
            continue
        parent = top
        for step in group:
            if step is not None:
                if step not in groups:
                    groups[step] = bpy.data.collections.new(step)
                    parent.children.link(groups[step])
                parent = groups[step]
        mesh, owner = meshes[name]
        obj = bpy.data.objects.new(name, mesh)
        parent.objects.link(obj)
        bind(obj, owner, rig, data)
    return rig


def make_nodes(nodes, meshes, collection, parent, offset):
    for entry in nodes:
        obj = bpy.data.objects.new(entry["name"], meshes[entry["mesh"]][0] if entry["mesh"] else None)
        collection.objects.link(obj)
        obj.parent = parent
        obj.location = place(entry["pos"]) + offset
        if entry["half_turn"]:
            obj.rotation_euler = (0, 0, math.pi)
        obj.scale = (entry["scale"],) * 3
        if obj.type == "EMPTY":
            obj.empty_display_size = 0.05 if parent else 0.5
        make_nodes(entry["children"], meshes, collection, obj, Vector())


def layer_of(name, layer=None):
    layer = layer or bpy.context.view_layer.layer_collection
    if layer.name == name:
        return layer
    for child in layer.children:
        found = layer_of(name, child)
        if found:
            return found
    return None


def lowest(nodes, data):
    return min([min(p[1] for p in data["meshes"][n["mesh"]]["pos"]) for n in nodes if n["mesh"]] or [0])


def without_paths(path, folder):
    """Blender writes the paths of this PC into the file, and a path can hold the name of the user. Clear them."""
    with open(path, "rb") as file:
        data = file.read()
    starts = {p.encode("utf-8") for root in (folder, os.path.expanduser("~")) for p in (root, root.replace("\\", "/"))}
    for start in starts:
        data = re.sub(re.escape(start) + rb"[^\0]*", lambda m: b"\0" * len(m.group()), data)
    if any(start.lower() in data.lower() for start in starts):
        fail("the .blend file still has a path of this PC")
    with open(path, "wb") as file, gzip.GzipFile(filename="", mode="wb", fileobj=file, mtime=0) as packed:
        packed.write(data)


def make_blend(data, folder):
    scene = empty_file()
    path = os.path.join(folder, "sub_rosa.blend")
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=path)      # the pictures have paths from this file
    materials = make_materials(data, folder)
    meshes = {name: make_mesh(name, info, materials) for name, info in data["meshes"].items()}
    tops = {}
    for name in ("Human", "Vehicles", "Items", "World"):
        tops[name.lower()] = bpy.data.collections.new(name)
        scene.collection.children.link(tops[name.lower()])
    make_human(data, meshes, tops["human"])
    count, x = {}, 0.0
    for file_name, info in data["files"].items():
        folder_name, name = file_name.split("/")
        if folder_name == "human":
            continue
        collection = bpy.data.collections.new(name)
        tops[folder_name].children.link(collection)
        number = count[folder_name] = count.get(folder_name, -1) + 1
        if folder_name == "vehicles":       # one row behind the human
            offset = Vector((-10 + 3.5 * number, -12, info["lift"]))
            if name.startswith("wheel"):
                offset.z = 0.375
        else:
            columns, step, start = ROWS[folder_name]
            offset = Vector((start + step * (number % columns), step * (number // columns) - (2 if folder_name == "items" else 12),
                             -lowest(info["nodes"], data)))
        make_nodes(info["nodes"], meshes, collection, None, offset)
    for group in ("Outfits", "Skins", "Eyes", "Hair"):
        for child in layer_of(group).children:
            child.exclude = child.name not in SHOWN
    layer_of("Sunglasses").exclude = True
    light = bpy.data.objects.new("sun", bpy.data.lights.new("sun", "SUN"))
    light.data.energy = 2.5
    light.rotation_euler = (math.radians(50), math.radians(10), math.radians(160))
    scene.collection.objects.link(light)
    for screen in bpy.data.screens:     # the views show the textures when the file opens
        for area in screen.areas:
            for space in area.spaces:
                if space.type == "VIEW_3D":
                    space.shading.type = "MATERIAL"
    bpy.ops.file.pack_all()
    bpy.ops.wm.save_as_mainfile(filepath=path, compress=False)
    without_paths(path, folder)
    print("PACK blend file: %d objects, %d meshes, %d materials" % (len(bpy.data.objects), len(bpy.data.meshes), len(bpy.data.materials)))


# ---- the check ----

def set_pose(rig, data):
    """Turn each bone as the game does. Blender finds the places alone, so this also checks the joints."""
    worst = 0.0
    for bone in data["bones"]:
        pose = rig.pose.bones[bone["name"]]
        turn = (GAME_TO_BLENDER @ Matrix(bone["pose"]) @ GAME_TO_BLENDER.transposed()).to_4x4()
        pose.matrix = Matrix.Translation(pose.head) @ turn @ rig.data.bones[bone["name"]].matrix_local.to_3x3().to_4x4()
        bpy.context.view_layer.update()
        if bone["parent"] >= 0:
            worst = max(worst, pose.location.length)
    if worst > TOLERANCE:
        fail("a joint of the rig is %.5f m away from the joint of the game" % worst)


def posed_points(obj, rig):
    graph = bpy.context.evaluated_depsgraph_get()
    shape = obj.evaluated_get(graph)
    mesh = shape.to_mesh()
    to_rig = rig.matrix_world.inverted() @ obj.matrix_world
    points = [to_rig @ v.co for v in mesh.vertices]
    shape.to_mesh_clear()
    return points


def distance(points, others):
    tree = KDTree(len(others))
    for i, p in enumerate(others):
        tree.insert(p, i)
    tree.balance()
    return max(tree.find(p)[2] for p in points)


def check_human(data, rig, objects, what):
    """Compare both ways: each vertex of Blender with the vertices of the game, and the other way round."""
    bpy.context.view_layer.update()
    set_pose(rig, data)
    for part, names in (("body", ("outfit", "hands")), ("head", ("head", "eyes")), ("hair", ("hair",)), ("shoes", ("shoes",))):
        points = [p for o in objects if o.name.partition("_")[0].partition(".")[0] in names for p in posed_points(o, rig)]
        game = [place(p) for p in data["posed"][part]]
        if not points:
            fail("%s has no %s" % (what, part))
        worst = max(distance(points, game), distance(game, points))
        if worst > TOLERANCE:
            fail("%s: a vertex of the %s is %.5f m away from the game" % (what, part, worst))
        print("PACK %s, %s in a pose: %d vertices, the largest distance to the game is %.7f m" % (what, part, len(points), worst))


# ---- the preview ----

def aim(camera, target, distance_, turn, tilt, lens=50):
    turn, tilt = math.radians(turn), math.radians(tilt)
    way = Vector((math.sin(turn) * math.cos(tilt), math.cos(turn) * math.cos(tilt), math.sin(tilt)))
    camera.location = Vector(target) + way * distance_
    camera.rotation_euler = (-way).to_track_quat("-Z", "Y").to_euler()
    camera.data.lens = lens


def render(scene, path, size=(1280, 720)):
    scene.render.resolution_x, scene.render.resolution_y = size
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)


def studio(scene):
    names = [e.identifier for e in type(scene.render).bl_rna.properties["engine"].enum_items]
    # Eevee makes a picture in seconds. Cycles needs a minute.
    scene.render.engine = next(n for n in ("BLENDER_EEVEE_NEXT", "BLENDER_EEVEE", "CYCLES") if n in names)
    scene.eevee.taa_render_samples = 16
    scene.render.image_settings.file_format = "JPEG"
    scene.render.image_settings.quality = 88
    for name in dir(scene.render):      # Blender writes the path of the file, the date and more into each picture
        if name.startswith("use_stamp_"):
            setattr(scene.render, name, False)
    if hasattr(scene.eevee, "use_gtao"):
        scene.eevee.use_gtao = True
        scene.eevee.gtao_distance = 0.5
    if hasattr(scene.eevee, "use_soft_shadows"):
        scene.eevee.use_soft_shadows = True
    camera = bpy.data.objects.new("preview camera", bpy.data.cameras.new("preview camera"))
    camera.data.clip_start = 0.1
    scene.collection.objects.link(camera)
    scene.camera = camera
    ground = bpy.data.meshes.new("preview ground")
    ground.from_pydata([(-90, -90, 0), (90, -90, 0), (90, 90, 0), (-90, 90, 0)], [], [(0, 1, 2, 3)])
    material = bpy.data.materials.new("preview ground")
    material.use_nodes = True
    material.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value = (0.35, 0.37, 0.4, 1)
    ground.materials.append(material)
    scene.collection.objects.link(bpy.data.objects.new("preview ground", ground))
    return camera


def clear(scene):
    """Take the copies of the last picture away, so each picture draws only what it shows."""
    for obj in [o for o in scene.collection.objects if o.type in ("MESH", "EMPTY") and o.name != "preview ground"]:
        bpy.data.objects.remove(obj)


def stand(scene, name, place_, turn=0.0):
    """Put a copy of a thing of the file at a place of the preview."""
    def copy(obj, parent):
        twin = obj.copy()
        scene.collection.objects.link(twin)
        twin.parent = parent
        for child in obj.children:
            copy(child, twin)
        return twin
    top = next(o for o in bpy.data.collections[name].objects if o.parent is None)
    twin = copy(top, None)
    twin.location = Vector(place_) + Vector((0, 0, top.location.z))
    twin.rotation_euler.z += math.radians(turn)


def outfits_row(scene, y):
    """One human for each outfit, each with another skin, hair and eyes."""
    lift = bpy.data.objects["rig"].location.z
    outfits = [c.name for c in bpy.data.collections["Outfits"].children]
    kinds = {name: [c.name for c in bpy.data.collections[name].children] for name in ("Skins", "Hair", "Eyes")}
    for number, outfit in enumerate(outfits):
        parts = [outfit, "Shoes"] + [names[number % len(names)] for names in kinds.values()]
        if number == len(outfits) - 1:
            parts.append("Sunglasses")
        for part in parts:
            for obj in bpy.data.collections[part].objects:
                twin = bpy.data.objects.new("preview", obj.data)
                twin.location = ((number - (len(outfits) - 1) / 2) * 0.95, y, lift)
                scene.collection.objects.link(twin)


def preview_things(scene, camera, folder):
    """Pictures of copies, so the file itself does not change."""
    wide = (1400, 612)
    layer_of("Human").exclude = True
    outfits_row(scene, 40)
    aim(camera, (0, 40, 1.0), 13, 0, 8, 36)
    render(scene, os.path.join(folder, "outfits.jpg"), wide)

    clear(scene)
    stand(scene, "town", (40, 40, 0))
    aim(camera, (40, 40, 0.9), 11, 35, 15, 45)
    render(scene, os.path.join(folder, "car.jpg"), (1200, 675))

    clear(scene)
    vehicles = [c.name for c in bpy.data.collections["Vehicles"].children]
    row = [n for n in vehicles if not n.startswith("wheel")]
    for number, name in enumerate(row):
        stand(scene, name, ((number - (len(row) - 1) / 2) * 3.6, 75, 0))
    aim(camera, (3, 73, 0), 56, 0, 30, 36)
    render(scene, os.path.join(folder, "vehicles.jpg"), wide)

    clear(scene)
    items = [c.name for c in bpy.data.collections["Items"].children if c.name != "door"]
    guns = [n for n in items if n.endswith("_loaded") or n == "unused_ak47"]
    disks = [n for n in items if n.endswith("_disk")]
    rest = ["open_briefcase", "briefcase", "cash", "bandage", "cell_phone", "cell_phone_black", "newspaper"]
    bills = [n for n in items if n.startswith("bill_")]
    magazines = [n for n in items if n.endswith("_magazine")]
    small = [n for n in items if n.endswith("_bullet") or n in ("45_bullets", "casing", "debris", "key")]
    for names, y, step, turn in ((guns, -0.2, 0.75, 65), (rest, 0.9, 0.86, 0), (disks, 1.8, 0.5, 0), (bills, 2.4, 0.4, 0), (magazines, 2.9, 0.4, 0)):
        for number, name in enumerate(names):
            stand(scene, name, (-40 + (number - (len(names) - 1) / 2) * step, 40 + y, 0), turn)
    aim(camera, (-40, 41.1, 0), 7.8, 0, 48, 45)
    render(scene, os.path.join(folder, "items.jpg"), (1400, 875))
    clear(scene)
    for number, name in enumerate(small):
        stand(scene, name, (-60 + (number - (len(small) - 1) / 2) * 0.11, 40, 0), 60)
    aim(camera, (-60, 40, 0), 1.6, 0, 35, 60)
    render(scene, os.path.join(folder, "small_items.jpg"), wide)

    clear(scene)
    world = [c.name for c in bpy.data.collections["World"].children]
    for number, name in enumerate(world):
        stand(scene, name, (-50 + (number - (len(world) - 1) / 2) * 4.5, 75, 0), 180)     # the screens are at the back
    aim(camera, (-48, 73, 2.5), 42, 25, 14, 40)
    render(scene, os.path.join(folder, "world.jpg"), wide)


def make_and_check(data, folder):
    make_blend(data, folder)
    check_human(data, bpy.data.objects["rig"], [o for o in bpy.context.view_layer.objects if o.type == "MESH" and o.vertex_groups], "sub_rosa.blend")
    # The .glb file, with the importer of Blender: what a user gets.
    empty_file()
    bpy.ops.import_scene.gltf(filepath=os.path.join(folder, "glb", "human", "human_goldmen.glb"))
    rig = next(o for o in bpy.data.objects if o.type == "ARMATURE")
    check_human(data, rig, [o for o in bpy.data.objects if o.type == "MESH" and o.vertex_groups], "human_goldmen.glb")


def make_preview(data, folder, preview):
    os.makedirs(preview, exist_ok=True)
    bpy.ops.wm.open_mainfile(filepath=os.path.join(folder, "sub_rosa.blend"))
    scene = bpy.context.scene
    camera = studio(scene)
    for name in ("Vehicles", "Items", "World"):
        layer_of(name).exclude = True
    aim(camera, (0, 0, 1.0), 4.2, 25, 8)
    render(scene, os.path.join(preview, "human_rest.jpg"), (640, 800))
    set_pose(bpy.data.objects["rig"], data)
    render(scene, os.path.join(preview, "human_pose.jpg"), (640, 800))
    preview_things(scene, camera, preview)
    print("PACK pictures: " + preview)


def main():
    scene_path, folder, *preview = (os.path.abspath(p) for p in sys.argv[sys.argv.index("--") + 1:])
    with open(scene_path, encoding="utf-8") as file:
        data = json.load(file)
    if preview:
        make_preview(data, folder, preview[0])
    else:
        make_and_check(data, folder)


main()
