"""Generate 05 — Stylized Indoor Plant in Scandinavian Planter (target <= 5,000 tris)."""

import math
import os
import sys
import bpy
from mathutils import Vector, Euler

sys.path.insert(0, os.path.dirname(__file__))
import common


def add_stylized_leaf(name, length, width, location, rotation, material):
    """Create a sculpted low-poly tropical leaf blade."""
    mesh = bpy.data.meshes.new(name + "_Mesh")
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)

    vertices = [(0.0, 0.0, 0.0)]
    for t, fullness in ((0.16, 0.28), (0.32, 0.46), (0.52, 0.5), (0.70, 0.43), (0.86, 0.24)):
        rib = 0.065 * math.sin(t * math.pi) - 0.026 * t * t
        vertices.extend((width * fullness * x, length * t, rib - 0.018 * abs(x)) for x in (-1, 0, 1))
    vertices.append((0.0, length, -0.033))
    faces = [(0, 2, 1), (0, 3, 2)]
    for start in range(1, 13, 3):
        for column in (0, 1):
            i = start + column
            faces.append((i, i + 1, i + 4, i + 3))
    faces.extend(((13, 14, 16), (14, 15, 16)))
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    common.apply_box_uv(mesh, uv_scale=2.0)
    for face in mesh.polygons:
        face.use_smooth = True
    thickness = obj.modifiers.new("Leaf thickness", 'SOLIDIFY')
    thickness.thickness = 0.003
    obj.location = Vector(location)
    obj.rotation_euler = Euler(rotation, 'XYZ')
    obj.data.materials.append(material)
    return obj


def build():
    common.reset_scene()
    out_dir = os.path.join(common.MODELS_EXPORT_DIR, "plant")

    wood_tex = common.ensure_procedural_texture(
        os.path.join(out_dir, "planter_wood.png"), kind="wood", base_rgb=(178, 138, 96)
    )

    mat_pot = common.create_material("CeramicPotCream", (0.90, 0.88, 0.84, 1.0), roughness=0.45)
    mat_wood = common.create_material("PlanterStandOak", (0.70, 0.54, 0.38, 1.0), roughness=0.55, texture_path=wood_tex)
    mat_soil = common.create_material("PlantSoilDark", (0.24, 0.18, 0.13, 1.0), roughness=0.95)
    mat_stem = common.create_material("PlantStemGreen", (0.22, 0.44, 0.24, 1.0), roughness=0.75)
    mat_leaf_a = common.create_material("LeafGreenRich", (0.24, 0.56, 0.30, 1.0), roughness=0.65)
    mat_leaf_b = common.create_material("LeafGreenFresh", (0.32, 0.64, 0.36, 1.0), roughness=0.65)

    # 1. Scandinavian wooden tripod stand
    for i in range(4):
        ang = i * (math.pi * 0.5) + math.pi * 0.25
        lx = math.cos(ang) * 0.155
        ly = math.sin(ang) * 0.155
        common.add_cylinder(f"StandLeg_{i}", 0.015, 0.017, 0.34, 10, (lx, ly, 0.17), mat_wood)
    common.add_box("StandCrossA", (0.31, 0.026, 0.026), (0.0, 0.0, 0.11), mat_wood, rotation=(0.0, 0.0, math.pi * 0.25))
    common.add_box("StandCrossB", (0.31, 0.026, 0.026), (0.0, 0.0, 0.11), mat_wood, rotation=(0.0, 0.0, -math.pi * 0.25))

    # 2. Ceramic pot + soil disk
    common.add_cylinder("CeramicPot", 0.135, 0.175, 0.30, 24, (0.0, 0.0, 0.27), mat_pot)
    common.add_cylinder("SoilSurface", 0.162, 0.162, 0.02, 20, (0.0, 0.0, 0.415), mat_soil)

    # Ba tầng lá xoay lệch góc, mỗi thân nối đúng vào gốc lá.
    tiers = (
        (8, 0.0, 0.146, 0.56, 0.311, 0.168, 21.0),
        (8, 32.5, 0.101, 0.72, 0.253, 0.151, 27.0),
        (6, 18.0, 0.065, 0.873, 0.192, 0.112, 58.0),
    )
    root = Vector((0.0, 0.0, 0.33))
    for tier, (count, offset, spread, height, length, width, tilt) in enumerate(tiers):
        for i in range(count):
            angle = math.radians(offset) + i * math.tau / count
            end = Vector((spread * math.cos(angle), spread * math.sin(angle), height + (0.035 if i % 2 else 0.0)))
            direction = end - root
            name = f"{tier}_{i}"
            common.add_cylinder(
                f"Stem_{name}", 0.006, 0.004, direction.length, 8, (root + end) * 0.5,
                mat_stem, rotation=direction.to_track_quat('Z', 'Y').to_euler(),
            )
            add_stylized_leaf(
                f"Leaf_{name}", length, width, end, (math.radians(tilt), 0.0, angle - math.pi * 0.5),
                mat_leaf_b if (i + tier) % 2 else mat_leaf_a,
            )

    return common.save_and_export("plant", "indoor_plant", preserve_materials=True)


if __name__ == "__main__":
    build()
