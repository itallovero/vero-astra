"""Run with UnrealEditor-Cmd -ExecutePythonScript on a clean generated content directory."""

import hashlib, json
from pathlib import Path
import unreal as u

BASE = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
ART = BASE / "Art"
DATA = json.loads((ART / "orla.json").read_text())
MARE = ART / "Mare"
EXTRA = json.loads((MARE / "mare.json").read_text())
PORT = json.loads((MARE / "porto.json").read_text())
SOL = json.loads((ART / "Sol/sol.json").read_text())
SURFACES = {
    "Asphalt": "Road",
    "Basalt": "Pavers",
    "Concrete": "Cement",
    "Oak": "Wood",
    "Ceramic": "Plaster",
}
ASSET = u.EditorAssetLibrary
TOOLS = u.AssetToolsHelpers.get_asset_tools()
GRAPH = u.MaterialEditingLibrary
LEVEL = u.get_editor_subsystem(u.LevelEditorSubsystem)
ACTORS = u.get_editor_subsystem(u.EditorActorSubsystem)
WORLD = "/Game/Orla/Orla"
ROOT = "/Game/Orla/"
textures = {}
materials = {}
meshes = {}


def setp(obj, **values):
    for name, value in values.items():
        obj.set_editor_property(name, value)
    return obj


def task(src, folder, options=None):
    t = setp(
        u.AssetImportTask(),
        filename=str(src),
        destination_path=ROOT + folder,
        destination_name=src.stem,
        automated=True,
        replace_existing=False,
        save=True,
    )
    if options:
        t.set_editor_property("options", options)
    TOOLS.import_asset_tasks([t])
    result = list(t.get_objects())
    if not result:
        raise RuntimeError("Import returned no objects for " + str(src))
    return result


def persist(obj):
    if not ASSET.save_loaded_asset(obj, only_if_is_dirty=False):
        raise RuntimeError(obj.get_path_name())


def texture(path):
    tex = task(path, "Detail")[0]
    if path.stem.endswith("_D"):
        setp(
            tex, srgb=True, compression_settings=u.TextureCompressionSettings.TC_DEFAULT
        )
        persist(tex)
        textures[path.stem] = tex
        return
    kind = (
        u.TextureCompressionSettings.TC_NORMALMAP
        if path.stem.endswith("_N")
        else u.TextureCompressionSettings.TC_MASKS
    )
    setp(tex, srgb=False, compression_settings=kind)
    persist(tex)
    textures[path.stem] = tex


def make_material(name, spec):
    m = TOOLS.create_asset(
        "M_" + name, ROOT + "Surface", u.Material, u.MaterialFactoryNew()
    )
    if not m:
        raise RuntimeError(name)
    translucent = spec["opacity"] < 1
    if translucent:
        setp(
            m,
            blend_mode=u.BlendMode.BLEND_TRANSLUCENT,
            translucency_lighting_mode=u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING,
        )
    if translucent or name in (
        "Enamel",
        "Sand",
        "Frond",
        "Shoot",
        "Hair",
        "Seal",
        "Morro",
        "Lona",
        "Nuvem",
    ):
        setp(m, two_sided=True)

    def expr(typ, **properties):
        return setp(GRAPH.create_material_expression(m, typ), **properties)

    def wire(src, target, pin="", channel=""):
        if not GRAPH.connect_material_expressions(src, channel, target, pin):
            raise RuntimeError("Pin " + pin)

    def out(src, pin, channel=""):
        if not GRAPH.connect_material_property(
            src, channel, getattr(u.MaterialProperty, "MP_" + pin)
        ):
            raise RuntimeError("Pin " + pin)

    def scalar(v):
        return expr(u.MaterialExpressionConstant, r=v)

    def multiply(a, b, channel=""):
        node = expr(u.MaterialExpressionMultiply)
        wire(a, node, "A")
        wire(b, node, "B", channel)
        return node

    tint = expr(
        u.MaterialExpressionVectorParameter,
        parameter_name="Tint",
        default_value=u.LinearColor(*spec["color"], 1),
    )
    rough = scalar(spec["roughness"])
    base = tint
    layer = name in {"L" + str(i).zfill(2) for i in range(26)}
    if layer or name in SURFACES:
        tile = SURFACES.get(name, name)

        def sample(suffix, kind):
            return expr(
                u.MaterialExpressionTextureSample,
                texture=textures[tile + "_" + suffix],
                sampler_type=getattr(u.MaterialSamplerType, "SAMPLERTYPE_" + kind),
            )

        albedo = sample("D", "COLOR")
        base = multiply(tint, albedo, "RGB")
        if layer:
            setp(m, two_sided=True)
            if name in ["L06", "L07", "L08", "L09", "L18", "L22", "L23", "L24", "L25"]:
                setp(
                    m, blend_mode=u.BlendMode.BLEND_MASKED, opacity_mask_clip_value=0.32
                )
                out(albedo, "OPACITY_MASK", "A")
        else:
            mask = sample("M", "MASKS")
            normal = sample("N", "NORMAL")
            out(mask, "AMBIENT_OCCLUSION", "R")
            out(normal, "NORMAL", "RGB")
            rough = multiply(scalar(1.0), mask, "G")
            base = multiply(
                albedo, scalar(0.52 if name in ("Asphalt", "Basalt") else 1.0)
            )
    elif spec["tile"]:
        tile = spec["tile"]
        uv = expr(
            u.MaterialExpressionTextureCoordinate,
            u_tiling=3.0 if tile == "weave" else 1.0,
            v_tiling=3.0 if tile == "weave" else 1.0,
        )
        mask = expr(
            u.MaterialExpressionTextureSample,
            texture=textures[tile + "_M"],
            sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS,
        )
        normal = expr(
            u.MaterialExpressionTextureSample,
            texture=textures[tile + "_N"],
            sampler_type=u.MaterialSamplerType.SAMPLERTYPE_NORMAL,
        )
        for sample in (mask, normal):
            wire(uv, sample, "UVs")
        base = multiply(tint, mask, "R")
        rough = multiply(rough, mask, "G")
        out(mask, "AMBIENT_OCCLUSION", "B")
        out(normal, "NORMAL", "RGB")
    if name in ["Asphalt", "Concrete", "Basalt", "Ceramic", "Lava", "Calcario"]:
        wet = expr(
            u.MaterialExpressionScalarParameter, parameter_name="Wet", default_value=0.0
        )
        lerp = expr(u.MaterialExpressionLinearInterpolate)
        wire(rough, lerp, "A")
        wire(scalar(0.14), lerp, "B")
        wire(wet, lerp, "Alpha")
        rough = lerp
    out(base, "BASE_COLOR")
    out(rough, "ROUGHNESS")
    out(scalar(spec["metallic"]), "METALLIC")
    if spec["emission"]:
        out(multiply(tint, scalar(spec["emission"])), "EMISSIVE_COLOR")
    if translucent:
        out(scalar(spec["opacity"]), "OPACITY")
    GRAPH.layout_material_expressions(m)
    GRAPH.recompile_material(m)
    persist(m)
    materials[name] = m


def mesh(name, info):
    extra = name in EXTRA["meshes"]
    file = (
        ART / "Sol"
        if name in SOL["meshes"]
        else MARE if extra or name in PORT["meshes"] else ART
    ) / (name + ".fbx")
    if hashlib.sha256(file.read_bytes()).hexdigest() != info["sha256"]:
        raise RuntimeError(file.name)
    sk = name == "Viajante" or extra
    kind = (
        u.FBXImportType.FBXIT_SKELETAL_MESH if sk else u.FBXImportType.FBXIT_STATIC_MESH
    )
    opt = setp(
        u.FbxImportUI(),
        automated_import_should_detect_type=False,
        mesh_type_to_import=kind,
        import_as_skeletal=sk,
        import_mesh=True,
        import_animations=sk,
        import_materials=False,
        import_textures=False,
        override_full_name=True,
    )
    fbx = opt.get_editor_property(
        "skeletal_mesh_import_data" if sk else "static_mesh_import_data"
    )
    setp(
        fbx,
        convert_scene=True,
        convert_scene_unit=True,
        force_front_x_axis=False,
        normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,
    )
    if not sk:
        setp(
            fbx,
            combine_meshes=True,
            auto_generate_collision=False,
            build_nanite=name in ["Banco", "Poste", "Coqueiro", "Bairro", "Calcada"],
        )
    else:
        setp(
            opt.get_editor_property("anim_sequence_import_data"),
            animation_length=u.FBXAnimationLengthImportType.FBXALIT_EXPORTED_TIME,
            use_default_sample_rate=True,
        )
    result = task(file, "Mesh", opt)
    obj = next(
        x for x in result if isinstance(x, u.SkeletalMesh if sk else u.StaticMesh)
    )
    expected = ROOT + "Mesh/" + name
    if obj.get_name() != name and not ASSET.rename_loaded_asset(obj, expected):
        raise RuntimeError(expected)
    if sk:
        animations = [x for x in result if isinstance(x, u.AnimSequence)]
        if not animations:
            animations = [
                u.load_asset(p)
                for p in ASSET.list_assets(ROOT + "Mesh")
                if name in p and isinstance(u.load_asset(p), u.AnimSequence)
            ]
        if len(animations) != 1 or animations[0].get_play_length() < 4.98:
            raise RuntimeError("Incomplete motion")
        if not ASSET.rename_loaded_asset(
            animations[0], ROOT + "Mesh/Movimento" + (name[-1] if extra else "")
        ):
            raise RuntimeError("Movimento")
        slots = obj.get_editor_property("materials")
    else:
        slots = obj.get_editor_property("static_materials")
        if name in [
            "Avenida",
            "Contorno",
            "Loja",
            "Oficina",
            "Banco",
            "Poste",
            "Mirante",
            "Solar",
            "Coqueiro",
            "Coco",
            "Gelo",
            "Trapiche",
            "GuardaSol",
            "HotelSolar",
        ]:
            body = obj.get_editor_property("body_setup")
            setp(
                body,
                collision_trace_flag=u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE,
            )
        bounds = obj.get_bounding_box()
        dims = bounds.max - bounds.min
        for a, b in zip([dims.x, dims.y, dims.z], info["bounds_cm"]):
            if abs(a - b) > max(2, b * 0.01):
                raise RuntimeError("Check axes and scale for " + name)
    for i, slot in enumerate(slots):
        key = str(slot.get_editor_property("material_slot_name"))
        if key not in materials:
            raise RuntimeError(name + " / unknown material " + key)
        if sk:
            setp(slot, material_interface=materials[key])
        else:
            obj.set_material(i, materials[key])
    if not slots:
        raise RuntimeError(name + " / no material slots")
    if sk:
        setp(obj, materials=slots)
    persist(obj)
    meshes[name] = obj


def spawn(cls, loc=(0, 0, 0), yaw=0):
    actor = ACTORS.spawn_actor_from_class(cls, u.Vector(*loc), u.Rotator(0, 0, yaw))
    if not actor:
        raise RuntimeError(str(cls))
    return actor


def component(actor, cls):
    result = actor.get_component_by_class(cls)
    if not result:
        raise RuntimeError(str(cls))
    return result


def landscape():
    if not LEVEL.new_level(WORLD):
        raise RuntimeError("Cannot create Orla map")
    spawn(u.PlayerStart, (-5115, 832, 110))
    for name, x, y, z, yaw, scale in DATA["layout"] + PORT["layout"] + SOL["layout"]:
        ob = spawn(u.StaticMeshActor, (x, y, z), yaw)
        ob.set_actor_label(name)
        ob.set_folder_path("Avenida/" + name)
        sm = component(ob, u.StaticMeshComponent)
        sm.set_mobility(u.ComponentMobility.MOVABLE)
        sm.set_static_mesh(meshes[name])
        ob.set_actor_scale3d(u.Vector(scale, scale, scale))
        if name not in ("Roda", "Cabine"):
            sm.set_mobility(u.ComponentMobility.STATIC)
        if name in (
            "Zebra",
            "Calcada",
            "Serra",
            "Bairro",
            "Roda",
            "Cabine",
            "MiranteBase",
        ):
            sm.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    sun = spawn(u.DirectionalLight, (0, 0, 1540))
    sc = component(sun, u.DirectionalLightComponent)
    sc.set_mobility(u.ComponentMobility.MOVABLE)
    setp(sc, atmosphere_sun_light=True)
    sc.set_intensity(26000.0)
    sun.set_actor_rotation(u.Rotator(0, -173, 23), False)
    moon = spawn(u.DirectionalLight, (0, 0, 1490))
    setp(moon, tags=[u.Name("Moon")])
    mc = component(moon, u.DirectionalLightComponent)
    mc.set_mobility(u.ComponentMobility.MOVABLE)
    setp(mc, atmosphere_sun_light=True, atmosphere_sun_light_index=1)
    mc.set_light_color(u.LinearColor(0.62, 0.74, 1.0, 1.0))
    mc.set_intensity(0.01)
    sky = component(spawn(u.SkyLight, (0, 0, 1530)), u.SkyLightComponent)
    sky.set_mobility(u.ComponentMobility.MOVABLE)
    setp(sky, real_time_capture=True)
    spawn(u.SkyAtmosphere)
    spawn(u.VolumetricCloud)
    fog = component(
        spawn(u.ExponentialHeightFog, (0, 0, 50)), u.ExponentialHeightFogComponent
    )
    fog.set_mobility(u.ComponentMobility.MOVABLE)
    setp(fog, volumetric_fog=True)
    for x, y in [(-5200, -1850), (-2600, -1850), (-5200, -2430), (-2600, -2430)]:
        lamp = component(spawn(u.PointLight, (x, y, 455)), u.PointLightComponent)
        lamp.set_mobility(u.ComponentMobility.MOVABLE)
        lamp.set_intensity(5600.0)
        lamp.set_attenuation_radius(1200.0)
    # Unshadowed practical lights, faded in after sunset by the pawn.
    for x, y, z, tint in (
        [(x, 1010, 596, (1.0, 0.58, 0.29)) for x in range(-10500, 4600, 1500)]
        + [(x, -5780, 574, (0.98, 0.75, 0.42)) for x in range(-11300, 5000, 2000)]
        + [
            (-15100, -3100, 579, (0.5, 0.77, 1.0)),
            (8100, -3100, 579, (0.5, 0.77, 1.0)),
            (-3900, 1840, 301, (1.0, 0.56, 0.22)),
            (3900, 1840, 301, (0.34, 0.79, 1.0)),
            (2000, 4310, 295, (1.0, 0.52, 0.22)),
            (-1840, -1025, 871, (0.32, 0.9, 1.0)),
        ]
    ):
        ob = spawn(u.PointLight, (x, y, z))
        setp(ob, tags=[u.Name("OrlaNight")])
        lamp = component(ob, u.PointLightComponent)
        lamp.set_mobility(u.ComponentMobility.MOVABLE)
        lamp.set_cast_shadows(False)
        lamp.set_light_color(u.LinearColor(*tint, 1.0))
        lamp.set_attenuation_radius(1080.0)
        lamp.set_intensity(1.0)
    # WaterBodyOcean renders outside its closed island spline, east of the waterfront.
    spawn(u.WaterZone, (-3400, 5300, -100))
    sea = spawn(u.WaterBodyOcean, (-3400, -4700, -100))
    spline = component(sea, u.SplineComponent)
    points = [
        u.Vector(x, y, -100)
        for x, y in [(-38000, -40000), (-38000, 3040), (33000, 3040), (33000, -40000)]
    ]
    spline.set_spline_points(points, u.SplineCoordinateSpace.WORLD, False)
    for i in range(len(points)):
        spline.set_spline_point_type(i, u.SplinePointType.LINEAR, False)
    spline.set_closed_loop(True, True)
    if not LEVEL.save_current_level():
        raise RuntimeError("Save failed")
    if not ASSET.save_directory("/Game/Orla", only_if_is_dirty=True, recursive=True):
        raise RuntimeError("Could not save content")


def run():
    if not u.SystemLibrary.get_engine_version().startswith("5.9."):
        raise RuntimeError("Use UE 5.9.x")
    for symbol in [
        "FbxImportUI",
        "WaterZone",
        "WaterBodyOcean",
        "MaterialEditingLibrary",
    ]:
        if not hasattr(u, symbol):
            raise RuntimeError(
                f"Missing Editor API {symbol}. Check UE version, Water and scripting plugins."
            )
    if ASSET.does_directory_exist("/Game/Orla") and ASSET.list_assets(
        "/Game/Orla", recursive=True
    ):
        raise RuntimeError(
            "Keep existing work. Use a clean checkout to generate /Game/Orla."
        )
    for filename, digest in EXTRA["textures"].items():
        path = MARE / filename
        if hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise RuntimeError(filename)
        texture(path)
    for i in range(26):
        make_material(
            f"L{i:02d}",
            dict(
                color=[1.0, 1.0, 1.0],
                roughness=0.52 if i < 6 else 0.74,
                metallic=0,
                emission=0,
                opacity=1,
                tile="",
            ),
        )
    for path in sorted(ART.glob("*.png")):
        texture(path)
    audio = task(ART / "Motor.wav", "Audio")[0]
    setp(audio, looping=True)
    persist(audio)
    for name, spec in DATA["materials"].items():
        make_material(name, spec)
    for name, spec in SOL["materials"].items():
        make_material(name, spec)
    for name, info in SOL["meshes"].items():
        mesh(name, info)
    for name, info in DATA["meshes"].items():
        mesh(name, info)
    for name, info in EXTRA["meshes"].items():
        mesh(name, info)
    for name, info in PORT["meshes"].items():
        mesh(name, info)
    landscape()
    if not (BASE / "Content/Orla/Orla.umap").is_file():
        raise RuntimeError(WORLD)
    u.log("ORLA_IMPORT_OK " + str(len(meshes)))


run()
