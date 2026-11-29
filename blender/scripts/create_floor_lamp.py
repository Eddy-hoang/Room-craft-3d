"""Generate 06 — Modern Tripod Floor Lamp (target <= 2,000 triangles)."""

import math
import os
import sys

import bpy

sys.path.insert(0, os.path.dirname(__file__))
import common


def add_linen_shade(height, center_z, material):
    segments = 72
    vertices, faces = [], []
    for z, radius in ((-height * 0.5, 0.23), (-height * 0.46, 0.228),
                      (height * 0.46, 0.185), (height * 0.5, 0.183)):
        for i in range(segments):
            angle = math.tau * i / segments
            # Các nếp vải nông chạy dọc chụp đèn và kết thúc gần đường viền.
            r = radius - 0.006 * (0.5 + 0.5 * math.cos(angle * 12))
            vertices.append((r * math.cos(angle), r * math.sin(angle), z))
    for ring in range(3):
        for i in range(segments):
            j = (i + 1) % segments
            base = ring * segments
            faces.append((base + i, base + j, base + segments + j, base + segments + i))
    mesh = bpy.data.meshes.new("PleatedShadeMesh")
    mesh.from_pydata(vertices, [], faces)
    obj = bpy.data.objects.new("LinenShade", mesh)
    bpy.context.collection.objects.link(obj)
    obj.location.z = center_z
    mesh.materials.append(material)
    uv = mesh.uv_layers.new()
    for face in mesh.polygons:
        interval = face.index % segments
        for corner, loop_index in enumerate(face.loop_indices):
            vertex = mesh.vertices[mesh.loops[loop_index].vertex_index]
            u = (interval + int(corner in (1, 2))) / segments
            uv.data[loop_index].uv = (u * 3.0, vertex.co.z / height + 0.5)
        face.use_smooth = True
    shell = obj.modifiers.new("Fabric lining", 'SOLIDIFY')
    shell.thickness = 0.002


def build():
    common.reset_scene()
    out_dir = os.path.join(common.MODELS_EXPORT_DIR, "floor_lamp")

    wood_tex = common.ensure_procedural_texture(
        os.path.join(out_dir, "lamp_oak.png"), kind="wood", base_rgb=(176, 134, 90)
    )
    shade_tex = common.ensure_procedural_texture(
        os.path.join(out_dir, "lamp_linen_cream.png"), kind="fabric", base_rgb=(238, 230, 212)
    )

    mat_wood = common.create_material("FloorLampOak", (0.69, 0.52, 0.35, 1.0), roughness=0.55, texture_path=wood_tex)
    mat_brass = common.create_material("FloorLampBrass", (0.80, 0.66, 0.38, 1.0), roughness=0.30, metallic=0.8)
    mat_shade = common.create_material("FloorLampLinenShade", (0.93, 0.90, 0.83, 1.0), roughness=0.88, texture_path=shade_tex)
    mat_bulb = common.create_material("FloorLampBulb", (0.98, 0.94, 0.78, 1.0), roughness=0.20)

    # 3 splayed Scandinavian oak tripod legs meeting at collar z = 1.24m
    collar_z = 1.24
    leg_len = 1.28
    splay_r = 0.24
    for i in range(3):
        ang = i * (2.0 * math.pi / 3.0) + math.radians(30.0)
        foot_x = math.cos(ang) * splay_r
        foot_y = math.sin(ang) * splay_r
        mid_x = foot_x * 0.55
        mid_y = foot_y * 0.55
        tilt = math.atan2(splay_r * 0.82, collar_z)
        common.add_cylinder(
            f"TripodLeg_{i}",
            0.013,
            0.018,
            leg_len,
            12,
            (mid_x, mid_y, collar_z * 0.5),
            mat_wood,
            rotation=(math.sin(ang) * tilt, -math.cos(ang) * tilt, 0.0),
        )

    # Brass collar + upper stem + inner bulb
    common.add_cylinder("BrassCollar", 0.044, 0.044, 0.055, 18, (0.0, 0.0, collar_z), mat_brass)
    common.add_cylinder("UpperStem", 0.012, 0.012, 0.20, 14, (0.0, 0.0, collar_z + 0.11), mat_brass)
    common.add_uv_sphere("BulbSphere", 0.042, 14, 10, (0.0, 0.0, collar_z + 0.22), mat_bulb)

    add_linen_shade(0.34, collar_z + 0.24, mat_shade)

    return common.save_and_export("floor_lamp", "floor_lamp", preserve_materials=True)


if __name__ == "__main__":
    build()
