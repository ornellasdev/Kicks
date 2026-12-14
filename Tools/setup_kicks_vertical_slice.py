import unreal


ASSET_TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
EDITOR_ASSET = unreal.EditorAssetLibrary
SUBOBJECT_SYS = unreal.get_engine_subsystem(unreal.SubobjectDataSubsystem)
SUBOBJECT_LIB = unreal.SubobjectDataBlueprintFunctionLibrary


def ensure_dir(content_path: str) -> None:
    if not EDITOR_ASSET.does_directory_exist(content_path):
        EDITOR_ASSET.make_directory(content_path)


def make_key(key_name: str) -> unreal.Key:
    key = unreal.Key()
    key.set_editor_property("key_name", key_name)
    return key


def load_or_create_input_action(package_path: str, asset_name: str, value_type: unreal.InputActionValueType) -> unreal.InputAction:
    full_path = f"{package_path}/{asset_name}"
    if EDITOR_ASSET.does_asset_exist(full_path):
        action = EDITOR_ASSET.load_asset(full_path)
    else:
        factory = unreal.InputAction_Factory() if hasattr(unreal, "InputAction_Factory") else None
        if factory:
            action = ASSET_TOOLS.create_asset(asset_name, package_path, unreal.InputAction, factory)
        else:
            action = ASSET_TOOLS.create_asset(asset_name, package_path, unreal.InputAction, None)
    action.set_editor_property("value_type", value_type)
    EDITOR_ASSET.save_loaded_asset(action)
    return action


def add_mapping(
    imc: unreal.InputMappingContext,
    action: unreal.InputAction,
    key_name: str,
    negate: bool = False,
    swizzle_yxz: bool = False,
    triggers: list | None = None,
) -> None:
    # map_key() devolve uma CÓPIA do FEnhancedActionKeyMapping: alterar o retorno não grava no IMC.
    # Por isso os modificadores/gatilhos são escritos de volta no array DefaultKeyMappings.Mappings.
    imc.map_key(action, make_key(key_name))
    modifiers = []
    if swizzle_yxz:
        swizzle = unreal.InputModifierSwizzleAxis(imc)
        swizzle.set_editor_property("order", unreal.InputAxisSwizzle.YXZ)
        modifiers.append(swizzle)
    if negate:
        neg = unreal.InputModifierNegate(imc)
        modifiers.append(neg)
    if modifiers or triggers:
        set_last_mapping_extras(imc, modifiers, triggers)


def set_last_mapping_extras(imc: unreal.InputMappingContext, modifiers: list, triggers: list | None) -> None:
    data = imc.get_editor_property("default_key_mappings")
    mappings = list(data.get_editor_property("mappings"))
    last = mappings[-1]
    if modifiers:
        last.set_editor_property("modifiers", modifiers)
    if triggers:
        last.set_editor_property("triggers", triggers)
    mappings[-1] = last
    data.set_editor_property("mappings", mappings)
    imc.set_editor_property("default_key_mappings", data)


def setup_enhanced_input() -> dict:
    input_dir = "/Game/Input"
    ensure_dir(input_dir)

    actions = {
        "MoveAction": load_or_create_input_action(input_dir, "IA_Move", unreal.InputActionValueType.AXIS2D),
        "SprintAction": load_or_create_input_action(input_dir, "IA_Sprint", unreal.InputActionValueType.BOOLEAN),
        "ShieldAction": load_or_create_input_action(input_dir, "IA_Shield", unreal.InputActionValueType.BOOLEAN),
        "PassShortAction": load_or_create_input_action(input_dir, "IA_PassShort", unreal.InputActionValueType.BOOLEAN),
        "PassThroughAction": load_or_create_input_action(input_dir, "IA_PassThrough", unreal.InputActionValueType.BOOLEAN),
        "CrossAction": load_or_create_input_action(input_dir, "IA_Cross", unreal.InputActionValueType.BOOLEAN),
        "ShootAction": load_or_create_input_action(input_dir, "IA_Shoot", unreal.InputActionValueType.BOOLEAN),
        "FinesseModAction": load_or_create_input_action(input_dir, "IA_FinesseMod", unreal.InputActionValueType.BOOLEAN),
        "ChipModAction": load_or_create_input_action(input_dir, "IA_ChipMod", unreal.InputActionValueType.BOOLEAN),
        "CancelAction": load_or_create_input_action(input_dir, "IA_CancelAction", unreal.InputActionValueType.BOOLEAN),
        "SkillStickAction": load_or_create_input_action(input_dir, "IA_SkillStick", unreal.InputActionValueType.AXIS2D),
        "FlickUpAction": load_or_create_input_action(input_dir, "IA_FlickUp", unreal.InputActionValueType.BOOLEAN),
        "TacticCycleLeftAction": load_or_create_input_action(input_dir, "IA_TacticCycleLeft", unreal.InputActionValueType.BOOLEAN),
        "TacticCycleRightAction": load_or_create_input_action(input_dir, "IA_TacticCycleRight", unreal.InputActionValueType.BOOLEAN),
        "TacticOffenseQuickAction": load_or_create_input_action(input_dir, "IA_TacticOffenseQuick", unreal.InputActionValueType.BOOLEAN),
        "TacticDefenseQuickAction": load_or_create_input_action(input_dir, "IA_TacticDefenseQuick", unreal.InputActionValueType.BOOLEAN),
    }

    imc_path = f"{input_dir}/IMC_KicksGlobal"
    if EDITOR_ASSET.does_asset_exist(imc_path):
        imc = EDITOR_ASSET.load_asset(imc_path)
    else:
        imc = ASSET_TOOLS.create_asset("IMC_KicksGlobal", input_dir, unreal.InputMappingContext, None)

    imc.unmap_all()

    # 2D Movement (Left Stick + WASD)
    add_mapping(imc, actions["MoveAction"], "Gamepad_Left2D")
    add_mapping(imc, actions["MoveAction"], "D")
    add_mapping(imc, actions["MoveAction"], "A", negate=True)
    add_mapping(imc, actions["MoveAction"], "W", swizzle_yxz=True)
    add_mapping(imc, actions["MoveAction"], "S", negate=True, swizzle_yxz=True)

    # 2D Skill Stick / GK R3+RS (Right Stick + Arrow Keys)
    add_mapping(imc, actions["SkillStickAction"], "Gamepad_Right2D")
    add_mapping(imc, actions["SkillStickAction"], "Right")
    add_mapping(imc, actions["SkillStickAction"], "Left", negate=True)
    add_mapping(imc, actions["SkillStickAction"], "Up", swizzle_yxz=True)
    add_mapping(imc, actions["SkillStickAction"], "Down", negate=True, swizzle_yxz=True)

    digital_bindings = [
        ("SprintAction", ["Gamepad_RightTrigger", "LeftShift"]),
        ("ShieldAction", ["Gamepad_LeftTrigger", "LeftControl"]),
        ("PassShortAction", ["Gamepad_FaceButton_Bottom", "J"]),
        ("PassThroughAction", ["Gamepad_FaceButton_Top", "K"]),
        ("CrossAction", ["Gamepad_FaceButton_Left", "U"]),
        ("ShootAction", ["Gamepad_FaceButton_Right", "SpaceBar"]),
        ("FinesseModAction", ["Gamepad_RightShoulder", "E"]),
        ("ChipModAction", ["Gamepad_LeftShoulder", "Q"]),
        ("CancelAction", ["RightMouseButton"]),
        ("FlickUpAction", ["Gamepad_RightThumbstick", "F"]),
        ("TacticCycleLeftAction", ["Gamepad_DPad_Left", "One"]),
        ("TacticCycleRightAction", ["Gamepad_DPad_Right", "Two"]),
        ("TacticOffenseQuickAction", ["Gamepad_DPad_Up", "Three"]),
        ("TacticDefenseQuickAction", ["Gamepad_DPad_Down", "Four"]),
    ]

    for prop_name, keys in digital_bindings:
        for k in keys:
            add_mapping(imc, actions[prop_name], k)

    # Cancelamento no gamepad (#10): LT + RT juntos (acorde com a ação de Sprint em RT).
    chord = unreal.InputTriggerChordAction(imc)
    chord.set_editor_property("chord_action", actions["SprintAction"])
    add_mapping(imc, actions["CancelAction"], "Gamepad_LeftTrigger", triggers=[chord])

    EDITOR_ASSET.save_loaded_asset(imc)
    unreal.log("KICKS Setup: Enhanced Input (16 UInputActions + IMC_KicksGlobal) salvo.")
    return {"imc": imc, "actions": actions}


def create_solid_color_material(package_path: str, asset_name: str, r: float, g: float, b: float, roughness: float = 0.65) -> unreal.Material:
    full_path = f"{package_path}/{asset_name}"
    if EDITOR_ASSET.does_asset_exist(full_path):
        mat = EDITOR_ASSET.load_asset(full_path)
        if unreal.MaterialEditingLibrary.get_num_material_expressions(mat) > 0:
            return mat
    else:
        factory = unreal.MaterialFactoryNew()
        mat = ASSET_TOOLS.create_asset(asset_name, package_path, unreal.Material, factory)

    color_expr = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant3Vector, -300, -100
    )
    color_expr.set_editor_property("constant", unreal.LinearColor(r, g, b, 1.0))
    unreal.MaterialEditingLibrary.connect_material_property(
        color_expr, "", unreal.MaterialProperty.MP_BASE_COLOR
    )

    rough_expr = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant, -300, 120
    )
    rough_expr.set_editor_property("r", roughness)
    unreal.MaterialEditingLibrary.connect_material_property(
        rough_expr, "", unreal.MaterialProperty.MP_ROUGHNESS
    )

    try:
        unreal.MaterialEditingLibrary.recompile_material(mat)
    except Exception as exc:
        unreal.log_warning(f"KICKS Setup: compilacao do shader de {asset_name} adiada para o Editor ({exc}).")

    EDITOR_ASSET.save_loaded_asset(mat)
    return mat


def create_goal_net_material(package_path: str, asset_name: str) -> unreal.Material:
    """Rede da baliza (#8): translúcida, dupla face e com material físico que amortece a bola."""
    full_path = f"{package_path}/{asset_name}"
    if EDITOR_ASSET.does_asset_exist(full_path):
        mat = EDITOR_ASSET.load_asset(full_path)
        if unreal.MaterialEditingLibrary.get_num_material_expressions(mat) > 0:
            return mat
    else:
        mat = ASSET_TOOLS.create_asset(asset_name, package_path, unreal.Material, unreal.MaterialFactoryNew())

    mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    mat.set_editor_property("two_sided", True)

    color_expr = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector, -300, -100)
    color_expr.set_editor_property("constant", unreal.LinearColor(0.95, 0.95, 0.95, 1.0))
    unreal.MaterialEditingLibrary.connect_material_property(color_expr, "", unreal.MaterialProperty.MP_BASE_COLOR)

    opacity_expr = unreal.MaterialEditingLibrary.create_material_expression(mat, unreal.MaterialExpressionConstant, -300, 120)
    opacity_expr.set_editor_property("r", 0.28)
    unreal.MaterialEditingLibrary.connect_material_property(opacity_expr, "", unreal.MaterialProperty.MP_OPACITY)

    phys_path = f"{package_path}/PM_KicksGoalNet"
    if EDITOR_ASSET.does_asset_exist(phys_path):
        phys_mat = EDITOR_ASSET.load_asset(phys_path)
    else:
        phys_mat = ASSET_TOOLS.create_asset("PM_KicksGoalNet", package_path, unreal.PhysicalMaterial, unreal.PhysicalMaterialFactoryNew())
    if phys_mat:
        try_set_prop(phys_mat, ["restitution"], 0.05)
        try_set_prop(phys_mat, ["friction"], 1.0)
        try_set_prop(phys_mat, ["override_restitution_combine_mode"], True)
        try:
            try_set_prop(phys_mat, ["restitution_combine_mode"], unreal.PhysicalMaterialCombineMode.MIN)
        except Exception:
            pass
        EDITOR_ASSET.save_loaded_asset(phys_mat)
        try_set_prop(mat, ["phys_material"], phys_mat)

    try:
        unreal.MaterialEditingLibrary.recompile_material(mat)
    except Exception as exc:
        unreal.log_warning(f"KICKS Setup: compilacao do shader de {asset_name} adiada para o Editor ({exc}).")

    EDITOR_ASSET.save_loaded_asset(mat)
    return mat


# ============================================================================
# Áudio de feedback (#7): sons sintetizados aqui e importados como SoundWave em /Game/Audio.
# Placeholders funcionais até existir sound design próprio; nenhum binário vai para o Git.
# ============================================================================

AUDIO_SAMPLE_RATE = 44100


def _synth(duration_s, fn):
    import math
    import random
    rng = random.Random(7)
    n = int(duration_s * AUDIO_SAMPLE_RATE)
    return [fn(i / AUDIO_SAMPLE_RATE, rng, math) for i in range(n)]


def _thump(freq, decay, noise_amt, noise_decay):
    def fn(t, rng, math):
        body = math.sin(2.0 * math.pi * freq * t * (1.0 - 0.35 * t)) * math.exp(-t * decay)
        click = (rng.random() * 2.0 - 1.0) * noise_amt * math.exp(-t * noise_decay)
        return body + click
    return fn


def _audio_recipes():
    def shot_perfect(t, rng, math):
        base = _thump(85.0, 22.0, 0.55, 90.0)(t, rng, math)
        chime_t = max(0.0, t - 0.04)
        chime = (math.sin(2 * math.pi * 1318.5 * chime_t) + 0.7 * math.sin(2 * math.pi * 1975.5 * chime_t)) * 0.35 * math.exp(-chime_t * 7.0) if t > 0.04 else 0.0
        return base + chime

    def save(t, rng, math):
        return (rng.random() * 2.0 - 1.0) * 0.8 * math.exp(-t * 45.0) + 0.6 * math.sin(2 * math.pi * 190.0 * t) * math.exp(-t * 30.0)

    def post(t, rng, math):
        partials = ((523.0, 1.0), (1412.0, 0.6), (2633.0, 0.35), (3870.0, 0.2))
        ring = sum(a * math.sin(2 * math.pi * f * t) for f, a in partials) * math.exp(-t * 6.0)
        return 0.45 * ring + 0.3 * (rng.random() * 2.0 - 1.0) * math.exp(-t * 120.0)

    def tackle(t, rng, math):
        env = min(1.0, t * 40.0) * math.exp(-t * 9.0)
        return (rng.random() * 2.0 - 1.0) * 0.6 * env + 0.4 * math.sin(2 * math.pi * 110.0 * t) * math.exp(-t * 25.0)

    def kickoff(t, rng, math):
        # Single blown whistle, two resonances and a short breath tail.
        tau = 2 * math.pi
        phase = tau * (3090*t - 5.8*(1-math.exp(-45*t))) + 0.54*math.sin(tau*23*t)
        env = min(1.0, t/0.025) * min(1.0, (0.64-t)/0.12)
        return env * (math.sin(phase) + 0.46*math.sin(phase*1.064) + 0.07*rng.uniform(-1,1))

    def whistle(t, rng, math):
        vibrato = 1.0 + 0.012 * math.sin(2 * math.pi * 28.0 * t)
        gate = 1.0 if (t < 0.32 or 0.42 < t < 1.05) else 0.0
        env = gate * min(1.0, (t % 0.42) * 60.0)
        tone = math.sin(2 * math.pi * 2750.0 * vibrato * t) + 0.25 * math.sin(2 * math.pi * 5500.0 * vibrato * t)
        return 0.45 * tone * env + 0.05 * (rng.random() * 2.0 - 1.0) * gate

    return {
        "S_KicksKickoff": (0.64, kickoff),
        "S_KicksPass": (0.18, _thump(140.0, 30.0, 0.35, 140.0)),
        "S_KicksShot": (0.30, _thump(85.0, 22.0, 0.55, 90.0)),
        "S_KicksShotPerfect": (0.55, shot_perfect),
        "S_KicksSave": (0.22, save),
        "S_KicksPost": (0.80, post),
        "S_KicksTackle": (0.35, tackle),
        "S_KicksGoal": (1.10, whistle),
    }


def _write_wav(path, samples):
    import struct
    import wave
    peak = max(1e-6, max(abs(s) for s in samples))
    gain = 0.89 / peak
    with wave.open(path, "wb") as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(AUDIO_SAMPLE_RATE)
        wav.writeframes(b"".join(struct.pack("<h", int(max(-1.0, min(1.0, s * gain)) * 32767)) for s in samples))


def setup_audio() -> None:
    import os
    audio_dir = "/Game/Audio"
    ensure_dir(audio_dir)

    temp_dir = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), "KicksAudio")
    os.makedirs(temp_dir, exist_ok=True)

    tasks = []
    for asset_name, (duration, fn) in _audio_recipes().items():
        if EDITOR_ASSET.does_asset_exist(f"{audio_dir}/{asset_name}"):
            continue
        wav_path = os.path.join(temp_dir, f"{asset_name}.wav")
        _write_wav(wav_path, _synth(duration, fn))
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", wav_path)
        task.set_editor_property("destination_path", audio_dir)
        task.set_editor_property("destination_name", asset_name)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        tasks.append(task)

    if tasks:
        ASSET_TOOLS.import_asset_tasks(tasks)
    unreal.log(f"KICKS Setup: Audio de feedback pronto em {audio_dir} ({len(tasks)} importados).")


def setup_materials() -> dict:
    mat_dir = "/Game/Materials"
    ensure_dir(mat_dir)

    mats = {
        "pitch": create_solid_color_material(mat_dir, "M_KicksPitchGrass", 0.045, 0.21, 0.055, 0.85),
        "lines": create_solid_color_material(mat_dir, "M_KicksPitchLines", 0.95, 0.95, 0.95, 0.6),
        "ball": create_solid_color_material(mat_dir, "M_KicksBall", 0.96, 0.96, 0.98, 0.35),
        "kit_home": create_solid_color_material(mat_dir, "M_KicksKitHome", 0.20, 0.04, 0.85, 0.55),
        "kit_away": create_solid_color_material(mat_dir, "M_KicksKitAway", 0.015, 0.015, 0.025, 0.60),
        "neon": create_solid_color_material(mat_dir, "M_KicksAccentNeon", 0.52, 1.0, 0.0, 0.30),
        "net": create_goal_net_material(mat_dir, "M_KicksGoalNet"),
    }
    # Os uniformes também pintam o manequim animado (#6): precisam valer para Skeletal Mesh.
    for key in ("kit_home", "kit_away"):
        if try_set_prop(mats[key], ["used_with_skeletal_mesh"], True):
            EDITOR_ASSET.save_loaded_asset(mats[key])
    unreal.log("KICKS Setup: Materiais do Brand Guide v2.0 criados.")
    return mats


def create_blueprint(package_path: str, asset_name: str, parent_class) -> unreal.Blueprint:
    full_path = f"{package_path}/{asset_name}"
    if EDITOR_ASSET.does_asset_exist(full_path):
        return EDITOR_ASSET.load_asset(full_path)

    factory = unreal.BlueprintFactory()
    factory.set_editor_property("parent_class", parent_class)
    bp = ASSET_TOOLS.create_asset(asset_name, package_path, unreal.Blueprint, factory)
    return bp


def add_static_mesh_subobject(
    bp: unreal.Blueprint,
    mesh_path: str,
    material: unreal.Material,
    rel_location: unreal.Vector,
    rel_scale: unreal.Vector,
    parent_idx: int = 0,
) -> None:
    handles = SUBOBJECT_SYS.k2_gather_subobject_data_for_blueprint(bp)
    if len(handles) <= parent_idx:
        return

    # Evita duplicar subobjects ao re-executar o script
    target_mesh = EDITOR_ASSET.load_asset(mesh_path)
    for h in handles:
        data = SUBOBJECT_LIB.get_data(h)
        obj = SUBOBJECT_LIB.get_object_for_blueprint(data, bp)
        if isinstance(obj, unreal.StaticMeshComponent):
            if obj.get_editor_property("static_mesh") == target_mesh and obj.get_editor_property("relative_location") == rel_location:
                return

    params = unreal.AddNewSubobjectParams()
    params.set_editor_property("parent_handle", handles[parent_idx])
    params.set_editor_property("new_class", unreal.StaticMeshComponent)
    params.set_editor_property("blueprint_context", bp)
    new_handle, fail_reason = SUBOBJECT_SYS.add_new_subobject(params)
    if not SUBOBJECT_LIB.is_handle_valid(new_handle):
        unreal.log_warning(f"KICKS Setup: falha ao adicionar StaticMeshComponent: {fail_reason}")
        return

    data = SUBOBJECT_LIB.get_data(new_handle)
    comp = SUBOBJECT_LIB.get_object_for_blueprint(data, bp)
    if comp:
        comp.set_editor_property("static_mesh", target_mesh)
        if material:
            comp.set_material(0, material)
        comp.set_editor_property("relative_location", rel_location)
        comp.set_editor_property("relative_scale3d", rel_scale)
        comp.set_collision_profile_name("NoCollision")


def setup_blueprints(input_data: dict, mats: dict) -> dict:
    core_dir = "/Game/Blueprints/Core"
    ball_dir = "/Game/Blueprints/Ball"
    char_dir = "/Game/Blueprints/Characters"
    ensure_dir(core_dir)
    ensure_dir(ball_dir)
    ensure_dir(char_dir)

    # 1. BP_KicksTeamPlayerController
    pc_bp = create_blueprint(core_dir, "BP_KicksTeamPlayerController", unreal.KicksTeamPlayerController)
    pc_cdo = unreal.get_default_object(pc_bp.generated_class())
    pc_cdo.set_editor_property("GlobalMappingContext", input_data["imc"])
    for prop_name, action_obj in input_data["actions"].items():
        pc_cdo.set_editor_property(prop_name, action_obj)
    unreal.BlueprintEditorLibrary.compile_blueprint(pc_bp)
    EDITOR_ASSET.save_loaded_asset(pc_bp)

    # 2. BP_KicksBall
    ball_bp = create_blueprint(ball_dir, "BP_KicksBall", unreal.KicksBall)
    add_static_mesh_subobject(
        ball_bp,
        "/Engine/BasicShapes/Sphere",
        mats["ball"],
        unreal.Vector(0.0, 0.0, 0.0),
        unreal.Vector(0.22, 0.22, 0.22),
        parent_idx=0,
    )
    unreal.BlueprintEditorLibrary.compile_blueprint(ball_bp)
    EDITOR_ASSET.save_loaded_asset(ball_bp)

    # 3. BP_KicksAthlete
    athlete_bp = create_blueprint(char_dir, "BP_KicksAthlete", unreal.KicksAthleteCharacter)
    add_static_mesh_subobject(
        athlete_bp,
        "/Engine/BasicShapes/Cylinder",
        mats["kit_home"],
        unreal.Vector(0.0, 0.0, -10.0),
        unreal.Vector(0.55, 0.55, 1.30),
        parent_idx=0,
    )
    add_static_mesh_subobject(
        athlete_bp,
        "/Engine/BasicShapes/Sphere",
        mats["lines"],
        unreal.Vector(0.0, 0.0, 72.0),
        unreal.Vector(0.28, 0.28, 0.28),
        parent_idx=0,
    )
    unreal.BlueprintEditorLibrary.compile_blueprint(athlete_bp)
    EDITOR_ASSET.save_loaded_asset(athlete_bp)

    # 4. GameModes (Training + Stadium 11v11)
    train_gm_bp = create_blueprint(core_dir, "BP_KicksTrainingGameMode", unreal.KicksTrainingGameMode)
    train_gm_cdo = unreal.get_default_object(train_gm_bp.generated_class())
    train_gm_cdo.set_editor_property("PlayerControllerClass", pc_bp.generated_class())
    train_gm_cdo.set_editor_property("BallClass", ball_bp.generated_class())
    train_gm_cdo.set_editor_property("AthleteClass", athlete_bp.generated_class())
    unreal.BlueprintEditorLibrary.compile_blueprint(train_gm_bp)
    EDITOR_ASSET.save_loaded_asset(train_gm_bp)

    match_gm_bp = create_blueprint(core_dir, "BP_KicksGameMode", unreal.KicksGameMode)
    match_gm_cdo = unreal.get_default_object(match_gm_bp.generated_class())
    match_gm_cdo.set_editor_property("PlayerControllerClass", pc_bp.generated_class())
    match_gm_cdo.set_editor_property("BallClass", ball_bp.generated_class())
    match_gm_cdo.set_editor_property("AthleteClass", athlete_bp.generated_class())
    unreal.BlueprintEditorLibrary.compile_blueprint(match_gm_bp)
    EDITOR_ASSET.save_loaded_asset(match_gm_bp)

    unreal.log("KICKS Setup: Blueprints compilados e vinculados ao C++.")
    return {
        "pc": pc_bp,
        "ball": ball_bp,
        "athlete": athlete_bp,
        "training_gm": train_gm_bp,
        "match_gm": match_gm_bp,
    }


def try_set_prop(obj, prop_names, value):
    for prop_name in prop_names:
        try:
            obj.set_editor_property(prop_name, value)
            return prop_name
        except Exception:
            continue
    unreal.log_warning(f"KICKS Setup: nenhuma propriedade encontrada em {obj} para {prop_names}.")
    return None


def spawn_box_mesh(
    actor_subsys,
    label: str,
    location: unreal.Vector,
    scale: unreal.Vector,
    material: unreal.Material,
    collision_profile: str = "NoCollision",
    mesh_path: str = "/Engine/BasicShapes/Cube",
):
    actor = actor_subsys.spawn_actor_from_class(unreal.StaticMeshActor, location, unreal.Rotator(0.0, 0.0, 0.0))
    actor.set_actor_label(label)
    smc = actor.get_component_by_class(unreal.StaticMeshComponent)
    smc.set_editor_property("static_mesh", EDITOR_ASSET.load_asset(mesh_path))
    if material:
        smc.set_material(0, material)
    actor.set_actor_scale3d(scale)
    smc.set_collision_profile_name(collision_profile)
    return actor


def add_center_marks(actor_subsys, material):
    import math
    segments, radius = 80, 915.0
    length = 2 * (radius + 7) * math.tan(math.pi / segments)
    for index in range(segments):
        angle = math.tau * index / segments
        line = spawn_box_mesh(actor_subsys, f"CenterArc_{index:02}",
                              unreal.Vector(radius * math.cos(angle), radius * math.sin(angle), 0.5),
                              unreal.Vector(0.14, length/100, 0.02), material)
        line.set_actor_rotation(unreal.Rotator(yaw=math.degrees(angle)), False)
        line.static_mesh_component.set_cast_shadow(False)
    spot = spawn_box_mesh(actor_subsys, "CenterSpot", unreal.Vector(0, 0, 0.6),
                          unreal.Vector(0.36, 0.36, 0.02), material, mesh_path="/Engine/BasicShapes/Cylinder")
    spot.static_mesh_component.set_cast_shadow(False)


def build_pitch_level(level_path: str, gamemode_bp, mats: dict) -> None:
    """gamemode_bp: Blueprint de GameMode ou uma classe C++ (ex.: unreal.KicksMenuGameMode.static_class())."""
    level_subsys = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_subsys = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    editor_subsys = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)

    if EDITOR_ASSET.does_asset_exist(level_path):
        cur_world = editor_subsys.get_editor_world()
        cur_pkg = cur_world.get_outer().get_path_name() if cur_world and cur_world.get_outer() else ""
        if cur_pkg != level_path:
            loaded = level_subsys.load_level(level_path)
            if not loaded:
                raise RuntimeError(f"KICKS Setup: falha ao carregar nivel existente {level_path}")

        active_world = editor_subsys.get_editor_world()
        active_pkg = active_world.get_outer().get_path_name() if active_world and active_world.get_outer() else ""
        if active_pkg != level_path:
            raise RuntimeError(f"KICKS Setup: mundo ativo '{active_pkg}' difere do esperado '{level_path}'")

        replaceable_classes = (
            unreal.DirectionalLight,
            unreal.SkyLight,
            unreal.SkyAtmosphere,
            unreal.ExponentialHeightFog,
            unreal.PostProcessVolume,
            unreal.PlayerStart,
            unreal.StaticMeshActor,
        )
        removed_count = 0
        for existing_actor in list(actor_subsys.get_all_level_actors()):
            if isinstance(existing_actor, replaceable_classes):
                if actor_subsys.destroy_actor(existing_actor):
                    removed_count += 1
        unreal.log(f"KICKS Setup: Nivel existente {level_path} limpo ({removed_count} atores removidos).")
    else:
        created = level_subsys.new_level(level_path)
        if not created:
            raise RuntimeError(f"KICKS Setup: falha ao criar novo nivel {level_path}")

    # Iluminação base + atmosfera + fog + exposição
    sun_rot = unreal.Rotator(roll=0.0, pitch=-50.0, yaw=35.0)
    dir_light = actor_subsys.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1500), sun_rot)
    dir_light.set_actor_label("SunLight")
    dir_light.set_actor_rotation(sun_rot, False)
    dir_comp = dir_light.get_component_by_class(unreal.DirectionalLightComponent)
    if dir_comp:
        dir_comp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
        dir_comp.set_editor_property("intensity", 8.0)
        try_set_prop(dir_comp, ["atmosphere_sun_light", "used_as_atmosphere_sun_light"], True)
    actual_rot = dir_light.get_actor_rotation()
    unreal.log(
        f"KICKS Setup: SunLight rot(pitch={actual_rot.pitch:.1f}, yaw={actual_rot.yaw:.1f}, roll={actual_rot.roll:.1f}) "
        f"mobility={dir_comp.get_editor_property('mobility') if dir_comp else 'None'} "
        f"intensity={dir_comp.get_editor_property('intensity') if dir_comp else 'None'}"
    )

    sky_light = actor_subsys.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 1200), unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
    sky_light.set_actor_label("StadiumSkyLight")
    sky_comp = sky_light.get_component_by_class(unreal.SkyLightComponent)
    if sky_comp:
        sky_comp.set_editor_property("mobility", unreal.ComponentMobility.MOVABLE)
        sky_comp.set_editor_property("real_time_capture", True)
        sky_comp.set_editor_property("intensity", 1.5)
        try_set_prop(sky_comp, ["lower_hemisphere_is_black"], False)
    unreal.log(
        f"KICKS Setup: SkyLight mobility={sky_comp.get_editor_property('mobility') if sky_comp else 'None'} "
        f"real_time_capture={sky_comp.get_editor_property('real_time_capture') if sky_comp else 'None'} "
        f"intensity={sky_comp.get_editor_property('intensity') if sky_comp else 'None'}"
    )

    sky_atmo = actor_subsys.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0), unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
    sky_atmo.set_actor_label("StadiumAtmosphere")

    height_fog = actor_subsys.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 0), unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
    height_fog.set_actor_label("StadiumFog")

    ppv = actor_subsys.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(0, 0, 0), unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0))
    ppv.set_actor_label("StadiumExposurePPV")
    try_set_prop(ppv, ["unbound"], True)
    ppv_settings = ppv.get_editor_property("settings")
    try_set_prop(ppv_settings, ["override_auto_exposure_min_brightness"], True)
    try_set_prop(ppv_settings, ["auto_exposure_min_brightness"], 0.5)
    try_set_prop(ppv_settings, ["override_auto_exposure_max_brightness"], True)
    try_set_prop(ppv_settings, ["auto_exposure_max_brightness"], 2.0)
    try_set_prop(ppv_settings, ["override_auto_exposure_bias"], True)
    try_set_prop(ppv_settings, ["auto_exposure_bias"], 0.0)
    ppv.set_editor_property("settings", ppv_settings)

    # PlayerStart neutro
    actor_subsys.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(0, 0, 100), unreal.Rotator(0, 0, 0))

    # Gramado oficial (12000 x 8500 x 100 cm -> topo em Z = 0)
    spawn_box_mesh(
        actor_subsys,
        "Kicks_PitchGround",
        unreal.Vector(0.0, 0.0, -50.0),
        unreal.Vector(120.0, 85.0, 1.0),
        mats["pitch"],
        collision_profile="BlockAll",
    )

    # Linhas oficiais (10500 x 6800 cm, espessura 12 cm, Z = 0.5 cm)
    line_t = 0.14  # 14 cm
    spawn_box_mesh(actor_subsys, "Line_TouchNorth", unreal.Vector(0.0, 3400.0, 0.5), unreal.Vector(105.0, line_t, 0.02), mats["lines"])
    spawn_box_mesh(actor_subsys, "Line_TouchSouth", unreal.Vector(0.0, -3400.0, 0.5), unreal.Vector(105.0, line_t, 0.02), mats["lines"])
    spawn_box_mesh(actor_subsys, "Line_GoalHome", unreal.Vector(-5250.0, 0.0, 0.5), unreal.Vector(line_t, 68.0, 0.02), mats["lines"])
    spawn_box_mesh(actor_subsys, "Line_GoalAway", unreal.Vector(5250.0, 0.0, 0.5), unreal.Vector(line_t, 68.0, 0.02), mats["lines"])
    spawn_box_mesh(actor_subsys, "Line_Halfway", unreal.Vector(0.0, 0.0, 0.5), unreal.Vector(line_t, 68.0, 0.02), mats["lines"])

    add_center_marks(actor_subsys, mats["lines"])

    # Grandes áreas (1650 x 4032 cm)
    for side_name, sign in [("Home", -1.0), ("Away", 1.0)]:
        box_front_x = sign * (5250.0 - 1650.0)
        box_mid_x = sign * (5250.0 - 825.0)
        spawn_box_mesh(actor_subsys, f"BoxFront_{side_name}", unreal.Vector(box_front_x, 0.0, 0.5), unreal.Vector(line_t, 40.32, 0.02), mats["lines"])
        spawn_box_mesh(actor_subsys, f"BoxTop_{side_name}", unreal.Vector(box_mid_x, 2016.0, 0.5), unreal.Vector(16.5, line_t, 0.02), mats["lines"])
        spawn_box_mesh(actor_subsys, f"BoxBot_{side_name}", unreal.Vector(box_mid_x, -2016.0, 0.5), unreal.Vector(16.5, line_t, 0.02), mats["lines"])

        # Baliza oficial 3D (732 cm largura x 244 cm altura em X = ±5250)
        goal_x = sign * 5250.0
        frame = [
            spawn_box_mesh(actor_subsys, f"GoalPost_Left_{side_name}", unreal.Vector(goal_x, -366.0, 122.0), unreal.Vector(0.14, 0.14, 2.44), mats["lines"], collision_profile="BlockAll"),
            spawn_box_mesh(actor_subsys, f"GoalPost_Right_{side_name}", unreal.Vector(goal_x, 366.0, 122.0), unreal.Vector(0.14, 0.14, 2.44), mats["lines"], collision_profile="BlockAll"),
            spawn_box_mesh(actor_subsys, f"GoalCrossbar_{side_name}", unreal.Vector(goal_x, 0.0, 244.0), unreal.Vector(0.14, 7.46, 0.14), mats["lines"], collision_profile="BlockAll"),
        ]
        for frame_actor in frame:
            # AKicksBall toca o som de trave ao bater em atores com esta tag (#7).
            frame_actor.set_editor_property("tags", [unreal.Name("KicksGoalFrame")])

        # Rede (#8): fundo, laterais e teto atrás da linha. Profundidade de 260 cm, maior que o
        # AKicksGoalVolume (240 cm), para o gol ser contado antes de a bola tocar o fundo.
        net_depth = 260.0
        net_t = 0.04  # 4 cm
        back_x = sign * (5250.0 + net_depth)
        mid_x = sign * (5250.0 + net_depth * 0.5)
        spawn_box_mesh(actor_subsys, f"GoalNet_Back_{side_name}", unreal.Vector(back_x, 0.0, 122.0), unreal.Vector(net_t, 7.46, 2.44), mats["net"], collision_profile="BlockAll")
        spawn_box_mesh(actor_subsys, f"GoalNet_Left_{side_name}", unreal.Vector(mid_x, -373.0, 122.0), unreal.Vector(net_depth / 100.0, net_t, 2.44), mats["net"], collision_profile="BlockAll")
        spawn_box_mesh(actor_subsys, f"GoalNet_Right_{side_name}", unreal.Vector(mid_x, 373.0, 122.0), unreal.Vector(net_depth / 100.0, net_t, 2.44), mats["net"], collision_profile="BlockAll")
        spawn_box_mesh(actor_subsys, f"GoalNet_Roof_{side_name}", unreal.Vector(mid_x, 0.0, 246.0), unreal.Vector(net_depth / 100.0, 7.46, net_t), mats["net"], collision_profile="BlockAll")

    # Placas LED da marca na lateral norte (+Y = 3850)
    spawn_box_mesh(actor_subsys, "LED_Board_North_Carbon", unreal.Vector(0.0, 3850.0, 55.0), unreal.Vector(102.0, 0.25, 1.1), mats["kit_away"], collision_profile="BlockAll")
    spawn_box_mesh(actor_subsys, "LED_Board_North_NeonStrip", unreal.Vector(0.0, 3835.0, 102.0), unreal.Vector(102.0, 0.06, 0.12), mats["neon"])

    # Configura GameMode Override no WorldSettings
    world = editor_subsys.get_editor_world()
    gm_name = "None"
    if world:
        ws = world.get_world_settings()
        gm_class = gamemode_bp.generated_class() if isinstance(gamemode_bp, unreal.Blueprint) else gamemode_bp
        ws.set_editor_property("default_game_mode", gm_class)
        gm_cls = ws.get_editor_property("default_game_mode")
        gm_name = gm_cls.get_name() if gm_cls else "None"

    all_actors = list(actor_subsys.get_all_level_actors())
    dir_lights = sum(1 for a in all_actors if isinstance(a, unreal.DirectionalLight))
    sky_lights = sum(1 for a in all_actors if isinstance(a, unreal.SkyLight))
    static_meshes = sum(1 for a in all_actors if isinstance(a, unreal.StaticMeshActor))
    active_pkg = world.get_outer().get_path_name() if world and world.get_outer() else "None"
    unreal.log(
        f"KICKS Setup: Verificacao {active_pkg} -> dir_lights={dir_lights}, sky_lights={sky_lights}, "
        f"static_meshes={static_meshes}, default_game_mode={gm_name}"
    )

    level_subsys.save_current_level()
    unreal.log(f"KICKS Setup: Nivel salvo em {level_path}.")


def main() -> None:
    input_data = setup_enhanced_input()
    mats = setup_materials()
    setup_audio()
    bps = setup_blueprints(input_data, mats)

    ensure_dir("/Game/Maps")
    build_pitch_level("/Game/Maps/L_KicksTraining", bps["training_gm"], mats)
    build_pitch_level("/Game/Maps/L_KicksStadium", bps["match_gm"], mats)
    # Menu principal offline (#16): mesmo campo como fundo, GameMode C++ sem atletas.
    build_pitch_level("/Game/Maps/L_KicksMenu", unreal.KicksMenuGameMode.static_class(), mats)

    EDITOR_ASSET.save_directory("/Game", only_if_is_dirty=True, recursive=True)
    unreal.log("KICKS Setup: Vertical Slice completo criado com sucesso!")


if __name__ == "__main__":
    main()
