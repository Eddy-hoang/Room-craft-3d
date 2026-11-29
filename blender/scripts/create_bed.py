"""Generate 02 — Modern Scandinavian Bed (target budget <= 4,000 triangles)."""

import math
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import common
import bpy


def add_duvet(linen, lining):
    # Tấm vải rủ qua mép nệm. Các hàng trên cùng tạo nếp lật ở đầu chăn.
    columns = (-1, -.98, -.94, -.88, -.72, -.5, -.25, 0, .25, .5, .72, .88, .94, .98, 1)
    rows = (-1.041, -1.031, -1.01, -.96, -.84, -.64, -.42, -.20, .02,
            .13, .15, .17, .20, .26, .31, .34)
    vertices, faces = [], []
    for row, y in enumerate(rows):
        for col, u in enumerate(columns):
            side_drop = max(0, (abs(u) - .92) / .08) ** 2
            foot_drop = max(0, (-.98 - y) / .061) ** 2
            ripple = math.sin(11*u + 2*y) * math.cos(4*y - u)
            fold = .028 * math.exp(-((y - .19) / .065) ** 2)
            z = .574 + .013*ripple + fold - .103*max(side_drop, foot_drop)
            vertices.append((.851*u, y + .008*math.sin(5*u + y), z))
            i = len(vertices) - 1
            if row and col:
                faces.append((i-len(columns)-1, i-len(columns), i, i-1))
    mesh = bpy.data.meshes.new("DuvetSurface")
    mesh.from_pydata(vertices, [], faces)
    mesh.update()
    obj = bpy.data.objects.new("BedDuvet", mesh)
    bpy.context.collection.objects.link(obj)
    mesh.materials.append(linen)
    mesh.materials.append(lining)
    for face in mesh.polygons:
        face.use_smooth = True
        face.material_index = int(face.center.y > .15)
    common.apply_planar_top_uv(mesh, 1.702, 2.14)
    subdiv = obj.modifiers.new("Fabric smoothing", 'SUBSURF')
    subdiv.levels = subdiv.render_levels = 1
    hem = obj.modifiers.new("Hem thickness", 'SOLIDIFY')
    hem.thickness = .009
    hem.use_rim_only = True


def add_pillow(name, x, material):
    obj = common.add_uv_sphere(name, 1, 20, 12, (x, .66, .606), material)
    # Biến mặt cầu thành gối căng ở giữa, mép thuôn và hơi nhăn ở đường may.
    for vertex in obj.data.vertices:
        a, b, c = vertex.co
        def puff(value, exponent):
            return math.copysign(abs(value) ** exponent, value)
        crease = 1 - .12 * abs(b)**2 * math.cos(12*a)**4
        vertex.co = (.35*puff(a, .62), .208*puff(b, .62),
                     .085*puff(c, .82)*crease + .025*b)
    for face in obj.data.polygons:
        face.use_smooth = True


def build():
    common.reset_scene()
    out_dir = os.path.join(common.MODELS_EXPORT_DIR, "bed")

    wood_tex = common.ensure_procedural_texture(
        os.path.join(out_dir, "bed_oak.png"), kind="wood", base_rgb=(184, 144, 102)
    )
    duvet_tex = common.ensure_procedural_texture(
        os.path.join(out_dir, "bed_linen_blue.png"), kind="fabric", base_rgb=(136, 158, 184)
    )

    mat_wood = common.create_material("BedOakWood", (0.72, 0.56, 0.40, 1.0), roughness=0.55, texture_path=wood_tex)
    mat_mattress = common.create_material("BedMattressWhite", (0.93, 0.92, 0.90, 1.0), roughness=0.85)
    mat_duvet = common.create_material("BedDuvetLinen", (0.53, 0.62, 0.72, 1.0), roughness=0.85, texture_path=duvet_tex)
    mat_pillow = common.create_material("BedPillowCream", (0.95, 0.94, 0.91, 1.0), roughness=0.82)

    # Width = 1.74m, Length = 2.14m (+Y headboard, -Y foot)
    leg_h = 0.18
    for sx in (-0.80, 0.80):
        for sy in (-0.98, 0.98):
            common.add_cylinder(
                f"BedLeg_{sx:.2f}_{sy:.2f}",
                radius_bottom=0.028,
                radius_top=0.036,
                depth=leg_h,
                segments=12,
                location=(sx, sy, leg_h * 0.5),
                material=mat_wood,
            )

    # Main wooden bed platform frame
    common.add_furniture_panel("BedFrameBase", (1.72, 2.10, 0.16), (0.0, 0.0, leg_h + 0.08), mat_wood, bevel_width=0.015, bevel_segments=3)

    # Tall minimalist Scandinavian headboard (+Y)
    common.add_furniture_panel("BedHeadboard", (1.74, 0.07, 0.88), (0.0, 1.03, leg_h + 0.44), mat_wood, bevel_width=0.018, bevel_segments=3)
    # Subtle upholstered headboard cushion insert
    common.add_furniture_panel("BedHeadboardPad", (1.58, 0.05, 0.52), (0.0, 0.98, leg_h + 0.56), mat_duvet, bevel_width=0.02, bevel_segments=3)

    # Thick beveled mattress
    common.add_furniture_panel("BedMattress", (1.62, 1.98, 0.22), (0.0, -0.02, leg_h + 0.25), mat_mattress, bevel_width=0.04, bevel_segments=3)

    add_duvet(mat_duvet, mat_mattress)
    for side, x in (("Left", -.40), ("Right", .40)):
        add_pillow(f"BedPillow_{side}", x, mat_pillow)

    return common.save_and_export("bed", "modern_bed", preserve_materials=True)


if __name__ == "__main__":
    build()
