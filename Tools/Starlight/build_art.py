"""Create the reusable Starlight models, materials and playable level in Unreal Editor.

Run with UnrealEditor-Cmd.exe -run=pythonscript -script=<this file>
-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities.
Generated OBJ intermediates stay in Saved/StarlightSource.
"""

from math import cos, pi, sin
from pathlib import Path
import sys

import unreal

ART = "/Game/Starlight/Art"
MAP = "/Game/Starlight/Lvl_Starlight"
ROOT = Path(unreal.Paths.project_dir()).resolve()
SOURCE = ROOT / "Saved" / "StarlightSource"
sys.path.insert(0, str(ROOT / "Tools" / "Starlight"))
from maintenance_art import PALETTE as SERVICE_PALETTE, make_models
from greenhouse_art import PALETTE as GLASSHOUSE_PALETTE, make_models as greenhouse_models
from reactor_art import PALETTE as REACTOR_PALETTE, make_models as reactor_models

PALETTE = {**SERVICE_PALETTE, **GLASSHOUSE_PALETTE, **REACTOR_PALETTE}


class Model:
    def __init__(self, name):
        self.name = name
        self.vertices = []
        self.faces = []

    def add(self, vertices, faces, material="Body"):
        offset = len(self.vertices)
        self.vertices.extend(vertices)
        self.faces.extend((material, [offset + index + 1 for index in face]) for face in faces)

    def section(self, rings, sides, cap=True, material="Body", offset=(0, 0)):
        vertices = []
        for z, rx, ry, phase in rings:
            vertices.extend(
                (offset[0] + rx * cos(phase + i * 2 * pi / sides),
                 offset[1] + ry * sin(phase + i * 2 * pi / sides), z)
                for i in range(sides)
            )
        faces = []
        for row in range(len(rings) - 1):
            here = row * sides
            for i in range(sides):
                j = (i + 1) % sides
                faces.append((here + i, here + j, here + sides + j, here + sides + i))
        if cap:
            last = (len(rings) - 1) * sides
            faces.append(tuple(reversed(range(sides))))
            faces.append(tuple(last + i for i in range(sides)))
        self.add(vertices, faces, material)

    def box(self, center, size, material="Body"):
        x, y, z = center
        a, b, c = (dimension / 2 for dimension in size)
        vertices = [(x + dx * a, y + dy * b, z + dz * c)
                    for dz in (-1, 1) for dx, dy in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        faces = [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5), (2, 3, 7, 6), (3, 0, 4, 7)]
        self.add(vertices, faces, material)

    def write(self):
        path = SOURCE / f"{self.name}.obj"
        lines = [f"mtllib Starlight.mtl", f"o {self.name}", "s off"]
        lines.extend(f"v {x:.4f} {y:.4f} {z:.4f}" for x, y, z in self.vertices)
        # Flat normals preserve the mineral facets. Planar UVs give each face a valid tangent basis.
        uv_count = 0
        normal_count = 0
        for material in dict.fromkeys(material for material, _ in self.faces):
            lines.append(f"usemtl {material}")
            for tint, face in self.faces:
                if tint != material:
                    continue
                points = [self.vertices[i-1] for i in face]
                normal = [0., 0., 0.]
                for p, q in zip(points, points[1:] + points[:1]):
                    for k in range(3):
                        i, j = (k+1) % 3, (k+2) % 3
                        normal[k] += (p[i]-q[i]) * (p[j]+q[j])
                length = sum(v*v for v in normal) ** .5
                if length < .000001:
                    continue
                lines.append("vn " + " ".join(f"{v/length:.7f}" for v in normal))
                normal_count += 1
                axis = max(range(3), key=lambda k: abs(normal[k]))
                refs = []
                for index, p in zip(face, points):
                    lines.append(f"vt {p[(axis+1)%3]/64:.7f} {p[(axis+2)%3]/64:.7f}")
                    uv_count += 1
                    refs.append(f"{index}/{uv_count}/{normal_count}")
                lines.append("f " + " ".join(refs))
        path.write_text("\n".join(lines) + "\n", encoding="ascii")
        return path


def models():
    crystal = Model("SM_Crystal")
    crystal.section([(-50, 21, 17, .23), (-30, 45, 49, .23), (22, 49, 46, .23), (53, 2, 4, .43)], 6)

    pad = Model("SM_Pad")
    pad.section([(-49, 41, 41, pi / 8), (-33, 53, 53, pi / 8), (31, 53, 53, pi / 8),
                 (48, 43, 43, pi / 8)], 8)

    ring = Model("SM_Ring")
    sides = 24
    for i in range(sides):
        a = 2 * pi * i / sides
        b = 2 * pi * (i + 1) / sides
        vertices = [(r * cos(angle), r * sin(angle), z)
                    for z in (-40, 40) for r, angle in ((42, a), (50, a), (50, b), (42, b))]
        ring.add(vertices, [(3, 2, 1, 0), (4, 5, 6, 7), (1, 2, 6, 5), (3, 0, 4, 7)])

    station = Model("SM_Supply")
    station.section([(-49, 50, 50, pi / 8), (-30, 47, 47, pi / 8), (26, 35, 38, pi / 8),
                     (43, 28, 35, pi / 8), (49, 22, 25, pi / 8)], 8)
    station.box((-28, 0, 15), (28, 64, 31))
    station.box((3, 0, 39), (36, 45, 14))

    cell = Model("SM_Cell")
    cell.section([(-49, 35, 35, pi / 6), (-36, 50, 50, pi / 6), (36, 50, 50, pi / 6),
                  (49, 35, 35, pi / 6)], 6)

    tool = Model("SM_PulseCarbine")
    tool.box((-40, 0, -7), (26, 14, 15))
    tool.box((-17, 0, 2), (34, 17, 19))
    tool.box((13, 0, 7), (40, 15, 15))
    tool.box((40, 0, 7), (34, 9, 10))
    tool.box((55, 0, 7), (12, 15, 18))
    tool.box((-14, 0, -17), (11, 10, 21))
    tool.box((5, 0, -9), (17, 13, 9))
    tool.box((-8, 0, 14), (33, 4, 4))
    tool.box((14, 8, 7), (27, 2.6, 4), "Energy")
    tool.box((14, -8, 7), (27, 2.6, 4), "Energy")
    tool.box((57, 0, 7), (11, 8, 7), "Energy")
    return (crystal, pad, ring, station, cell, tool)


def build_material(asset_tools, name, color, glow=(0, 0, 0), roughness=.43, metal=.3):
    if unreal.EditorAssetLibrary.does_asset_exist(f"{ART}/{name}"):
        return
    asset = asset_tools.create_asset(name, ART, unreal.Material, unreal.MaterialFactoryNew())
    editor = unreal.MaterialEditingLibrary
    for input_name, value in (
        ("MP_BASE_COLOR", color),
        ("MP_EMISSIVE_COLOR", glow),
        ("MP_ROUGHNESS", roughness),
        ("MP_METALLIC", metal),
    ):
        if isinstance(value, tuple):
            node = editor.create_material_expression(asset, unreal.MaterialExpressionConstant3Vector)
            node.set_editor_property("constant", unreal.LinearColor(*value, 1.0))
        else:
            node = editor.create_material_expression(asset, unreal.MaterialExpressionConstant)
            node.set_editor_property("r", value)
        editor.connect_material_property(node, "", getattr(unreal.MaterialProperty, input_name))
    if name in ("M_RoofGlass", "M_CloudedGlass", "M_FernLeaf", "M_FernShadow", "M_YoungLeaf"):
        asset.set_editor_property("two_sided", True)
    glass_opacity = {"M_FlaskGlass": .19, "M_RoofGlass": .35, "M_CloudedGlass": .61, "M_FieldPane": .23}
    if name in glass_opacity:
        asset.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        opacity = editor.create_material_expression(asset, unreal.MaterialExpressionConstant)
        opacity.set_editor_property("r", glass_opacity[name])
        editor.connect_material_property(opacity, "", unreal.MaterialProperty.MP_OPACITY)
    editor.recompile_material(asset)
    unreal.EditorAssetLibrary.save_loaded_asset(asset, False)


def build_floor_material(asset_tools, name, diffuse, normal_map, color):
    if unreal.EditorAssetLibrary.does_asset_exist(f"{ART}/{name}"):
        return
    mat = asset_tools.create_asset(name, ART, unreal.Material, unreal.MaterialFactoryNew())
    lib = unreal.MaterialEditingLibrary
    def node(kind):
        return lib.create_material_expression(mat, kind)
    def connect(source, output, target, input_name):
        if not lib.connect_material_expressions(source, output, target, input_name):
            raise RuntimeError(f"Deck shader connection failed: {output} -> {input_name}")
    # Sample the lecture project's Starter Content on a two-metre grid in world space.
    world = node(unreal.MaterialExpressionWorldPosition)
    xy = node(unreal.MaterialExpressionComponentMask)
    xy.set_editor_property("r", True)
    xy.set_editor_property("g", True)
    connect(world, "", xy, "")
    uv = node(unreal.MaterialExpressionMultiply)
    uv.set_editor_property("const_b", .004)
    connect(xy, "", uv, "A")
    def sample(name, normal=False):
        tex = node(unreal.MaterialExpressionTextureSample)
        tex.set_editor_property("texture", unreal.EditorAssetLibrary.load_asset("/Game/StarterContent/Textures/" + name))
        if normal:
            tex.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        connect(uv, "", tex, "")
        return tex
    panels = sample(diffuse)
    tint = node(unreal.MaterialExpressionConstant3Vector)
    tint.set_editor_property("constant", unreal.LinearColor(*color,1.))
    painted = node(unreal.MaterialExpressionMultiply)
    connect(panels, "", painted, "A")
    connect(tint, "", painted, "B")
    lib.connect_material_property(painted, "", unreal.MaterialProperty.MP_BASE_COLOR)
    lib.connect_material_property(sample(normal_map,True), "", unreal.MaterialProperty.MP_NORMAL)
    rough = node(unreal.MaterialExpressionConstant)
    rough.set_editor_property("r", .73)
    lib.connect_material_property(rough,"",unreal.MaterialProperty.MP_ROUGHNESS)
    lib.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat, False)


def import_model(asset_tools, model, rebuild):
    target = f"{ART}/{model.name}"
    if unreal.EditorAssetLibrary.does_asset_exist(target) and not rebuild:
        return
    task = unreal.AssetImportTask()
    task.filename = str(model.write())
    task.destination_path = ART
    task.destination_name = model.name
    task.automated = True
    task.replace_existing = rebuild
    task.save = True
    options = unreal.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("import_mesh", True)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_materials", False)
    options.set_editor_property("import_textures", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    static = options.get_editor_property("static_mesh_import_data")
    static.set_editor_property("combine_meshes", True)
    static.set_editor_property("auto_generate_collision", True)
    task.options = options
    task.factory = unreal.FbxFactory()
    asset_tools.import_asset_tasks([task])
    mesh = unreal.EditorAssetLibrary.load_asset(target)
    if not mesh:
        raise RuntimeError(f"Model import did not produce {target}: {task.imported_object_paths}")
    if any(name in PALETTE for name, _ in model.faces):
        for index, slot in enumerate(mesh.get_editor_property("static_materials")):
            slot_name = str(slot.get_editor_property("material_slot_name"))
            material = unreal.EditorAssetLibrary.load_asset(f"{ART}/{slot_name}")
            if not material or slot_name not in PALETTE:
                raise RuntimeError(f"Unmatched slot {slot_name} on {target}")
            mesh.set_material(index, material)
        unreal.EditorAssetLibrary.save_loaded_asset(mesh, False)
    unreal.log(f"Starlight mesh ready: {target}, bounds {mesh.get_bounds().box_extent}")


def make_map():
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    mode_type = unreal.load_class(None, "/Script/TPSProject.StarlightGameMode")
    site_type = unreal.load_class(None, "/Script/TPSProject.StarlightSite")
    if not (mode_type and site_type):
        raise RuntimeError("The compiled Starlight classes could not be loaded.")
    if unreal.EditorAssetLibrary.does_asset_exist(MAP):
        if not levels.load_level(MAP):
            raise RuntimeError("The existing Starlight level could not be loaded.")
    elif not levels.new_level(MAP, False):
        raise RuntimeError("Could not create the Starlight level.")
    all_actors = actors.get_all_level_actors()
    if not any(actor.get_class() == site_type for actor in all_actors):
        site = actors.spawn_actor_from_class(site_type, unreal.Vector())
        site.set_actor_label("Starlight greenhouse")
    if not any(isinstance(actor, unreal.PlayerStart) for actor in all_actors):
        start = actors.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(-870, 0, 98), unreal.Rotator())
        start.set_actor_label("Service bay arrival")
    settings = next((actor for actor in actors.get_all_level_actors() if isinstance(actor, unreal.WorldSettings)), None)
    if settings:
        settings.set_editor_property("default_game_mode", mode_type)
    if not levels.save_current_level():
        raise RuntimeError("Could not save the Starlight level.")
    unreal.log("STARLIGHT_BUILD_ART_OK")


def main():
    SOURCE.mkdir(parents=True, exist_ok=True)
    (SOURCE / "Starlight.mtl").write_text(
        "newmtl Body\nKd 0.17 0.23 0.29\nnewmtl Energy\nKd 0.21 0.90 0.66\n" +
        "".join(f"newmtl {name}\nKd {color[0]} {color[1]} {color[2]}\n" for name, (color, *_) in PALETTE.items()),
        encoding="ascii")
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
    palette = {
        "M_Deck": ((.11, .16, .21), (.014, .023, .038), .52, .44),
        "M_Panel": ((.17, .235, .29), (.025, .04, .055), .42, .38),
        "M_Wall": ((.20, .32, .40), (.018, .034, .052), .39, .36),
        "M_Frame": ((.27, .43, .48), (.026, .061, .070), .43, .51),
        "M_Bulkhead": ((.09, .15, .21), (.018, .033, .053), .28, .68),
        "M_Offline": ((.16, .19, .21), (.02, .025, .03), .51, .24),
        "M_Foliage": ((.08, .44, .26), (.04, .19, .075), .52, .13),
        "M_Ice": ((.12, .50, .83), (.29, 1.60, 3.95), .31, .12),
        "M_Mint": ((.13, .69, .45), (.26, 3.10, 1.48), .29, .13),
        "M_Amber": ((.88, .46, .12), (3.85, 1.17, .16), .31, .13),
        "M_Flash": ((.64, .90, 1.00), (2.65, 5.30, 7.70), .33, .12),
    }
    for name, args in {**palette, **PALETTE}.items():
        build_material(asset_tools, name, *args)
    stars = unreal.EditorAssetLibrary.load_asset(f"{ART}/M_Ice")
    if not stars.get_editor_property("used_with_instanced_static_meshes"):
        stars.set_editor_property("used_with_instanced_static_meshes", True)
        unreal.MaterialEditingLibrary.recompile_material(stars)
        unreal.EditorAssetLibrary.save_loaded_asset(stars, False)
    rebuild = "-StarlightReimport" in unreal.SystemLibrary.get_command_line()
    build_floor_material(asset_tools, "M_ServiceDeck", "T_Concrete_Panels_D", "T_Concrete_Panels_N", (.13,.19,.21))
    build_floor_material(asset_tools, "M_HothouseSoil", "T_ground_Moss_D", "T_Ground_Moss_N", (.34,.45,.28))
    for model in models():
        import_model(asset_tools, model, rebuild)
    service_reimport = "-RebuildServiceArt" in unreal.SystemLibrary.get_command_line()
    for model in make_models(Model):
        import_model(asset_tools, model, rebuild or service_reimport)
    greenhouse_reimport = "-RebuildGreenhouseArt" in unreal.SystemLibrary.get_command_line()
    for model in greenhouse_models(Model):
        import_model(asset_tools, model, rebuild or greenhouse_reimport)
    reactor_reimport = "-RebuildReactorArt" in unreal.SystemLibrary.get_command_line()
    for model in reactor_models(Model):
        import_model(asset_tools, model, rebuild or reactor_reimport)
    make_map()


if __name__ == "__main__":
    main()



