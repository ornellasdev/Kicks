"""Bake in-place football clips on the project's Manny skeleton in Unreal Python."""
import math
import unreal as ue

V, Q = ue.Vector, ue.Quat
LIB = ue.AnimationLibrary
BASE = "/Game/Characters/Mannequins"
FOLDER = BASE + "/Anims/Football"
IDLE = ue.load_asset(BASE + "/Anims/Unarmed/MM_Idle")
FPS = 60

# Mesh axes: +Y forward, +X left. Keys in cm/degrees, with a fixed capsule root.
# frame, hip Y/Z, torso lean/yaw, right ankle Y/Z, toe pitch, left ankle Y/Z,
# left arm reach, right arm reach, arm spread. Frame 13 is ball contact.
REST = (-1, 94, 0, 0, -21, 9, 0, 11, 9, 0, 0, 0)
CLIPS = {
    "AS_KicksShot": [
        (0, *REST),
        (6, 3, 87, 12, 16, -62, 46, -46, 16, 9, 40, -30, 48),
        (9, 6, 86, 16, 10, -48, 29, -36, 16, 9, 32, -37, 50),
        (13, 12, 82, 11, -17, 45, 13, -6, 16, 9, -12, 20, 43),
        (18, 16, 87, 4, -34, 91, 62, 4, 16, 9, -45, 48, 35),
        (23, 13, 89, 11, -26, 78, 48, 2, 16, 9, -36, 38, 28),
        (30, 6, 87, 12, -12, 34, 10, 0, 10, 9, -14, 18, 16),
        (38, *REST),
    ],
    "AS_KicksStandingTackle": [
        (0, *REST),
        (4, 7, 78, 21, 4, 14, 18, 9, 1, 9, 16, -15, 28),
        (9, 27, 65, 29, -21, 89, 12, 15, -14, 9, -32, 26, 47),
        (12, 26, 65, 27, -19, 88, 10, 12, -14, 9, -32, 24, 43),
        (18, 9, 78, 15, -8, 28, 15, 5, -7, 9, -10, 16, 25),
        (26, *REST),
    ],
    "AS_KicksSprintTackle": [
        (0, *REST),
        (4, 8, 77, 25, 16, -22, 24, -25, 18, 9, 43, -40, 38),
        (9, 39, 54, 40, -25, 108, 11, 16, -20, 10, -48, 53, 55),
        (13, 42, 51, 42, -29, 112, 10, 22, -20, 12, -52, 55, 52),
        (19, 22, 72, 28, -15, 63, 9, 0, -29, 20, -23, 32, 43),
        (26, 4, 89, 13, 10, -8, 17, -12, 21, 9, 18, -24, 28),
        (30, *REST),
    ],
    "AS_KicksSlidingTackle": [
        (0, *REST),
        (5, 8, 64, 14, -8, 46, 14, 16, -10, 9, -29, 30, 35),
        (11, 6, 20, -37, -18, 90, 10, 55, 30, 10, -64, 42, 46),
        (18, 4, 14, -54, -23, 88, 10, 62, 35, 9, -72, 33, 44),
        (24, 1, 15, -38, -16, 84, 10, 56, 30, 9, -60, 26, 37),
        (31, -4, 26, 9, -6, 60, 10, 24, 6, 9, -41, 40, 29),
        (39, 9, 51, 35, 5, 43, 9, 0, -22, 11, 20, 48, 20),
        (49, 9, 81, 21, 2, 30, 9, 0, -10, 9, 12, 27, 15),
        (58, *REST),
    ],
}


# Keeper poses add lateral roll, lift and arm extension. Mirror around mesh Y.
for label, side in (("Left", 1), ("Right", -1)):
    CLIPS["AS_KicksDive" + label] = [
        (0, *REST, 0, 0, 0),
        (5, -5, 66, 25, 0, -18, 10, 0, 10, 10, 24, 24, 36, 15*side, 0, .15),
        (11, 0, 88, 11, 0, -22, 12, 0, 5, 9, 42, 42, 45, 54*side, 4, .82),
        (17, 2, 93, 6, 0, -23, 14, 0, 6, 9, 65, 65, 50, 81*side, 20, 1),
        (24, 3, 91, 7, 0, -26, 13, 0, 8, 9, 68, 68, 52, 88*side, -49, 1),
        (30, 4, 78, 9, 0, -23, 14, 0, 12, 12, 59, 59, 31, 87*side, -55, .65),
        (39, -9, 51, 23, 0, -30, 10, 0, 29, 10, 10, 10, 28, 38*side, 0, .1),
        (48, *REST, 0, 0, 0),
    ]
# Continuous set position with planted feet, shoulders forward and open hands.
CLIPS["AS_KicksReady"] = [
    (0, -9, 74, 22, 0, -4, 9, 0, 4, 9, 20, 20, 25, 0, 0, 1),
    (30, -8, 76, 20, 0, -4, 9, 0, 4, 9, 22, 22, 26, 0, 0, 1),
    (60, -9, 74, 22, 0, -4, 9, 0, 4, 9, 20, 20, 25, 0, 0, 1),
]
CLIPS["AS_KicksCatch"] = [
    (0, *REST, 0, 0, 0),
    (6, -6, 72, 18, 0, -20, 9, 0, 18, 9, 25, 25, 35, 0, 0, .45),
    (12, -7, 71, 21, 0, -21, 9, 0, 24, 9, 58, 58, 25, 0, 0, 1),
    (21, -8, 70, 27, 0, -21, 9, 0, 24, 9, 51, 51, 22, 0, 0, .84),
    (32, 0, 86, 12, 0, -20, 9, 0, 13, 9, 43, 43, 19, 0, 0, .76),
    (44, *REST, 0, 0, 0),
]

# Dribble touches: short in-place clips; gameplay supplies the body burst.
CLIPS["AS_KicksDribbleSide"] = [
    (0, *REST),
    (6, 2, 90, 8, 18, 4, 14, -10, 11, 9, 10, -10, 26),
    (12, 4, 88, 10, 30, 16, 10, -4, 11, 9, 16, -18, 32),
    (18, 2, 90, 7, 12, 0, 9, 0, 11, 9, 6, -8, 20),
    (24, *REST),
]
CLIPS["AS_KicksDribbleDragBack"] = [
    (0, *REST),
    (5, -2, 91, 4, 0, 12, 20, 10, 11, 9, 8, 8, 20),
    (11, -6, 90, -4, 0, -28, 16, -6, 11, 9, -6, 12, 26),
    (17, -4, 92, 4, 0, -30, 10, 0, 11, 9, 0, 6, 18),
    (24, *REST),
]
CLIPS["AS_KicksDribbleStepover"] = [
    (0, *REST),
    (5, 2, 90, 8, -15, 4, 22, 0, 11, 9, 12, -12, 30),
    (10, 4, 88, 10, -30, 24, 34, 6, 11, 9, 18, -18, 38),
    (15, 4, 87, 12, -10, 10, 12, 0, 11, 9, 10, -10, 30),
    (20, 2, 90, 8, 18, -10, 9, 0, 11, 9, -10, 14, 28),
    (26, *REST),
]
CLIPS["AS_KicksDribbleSpin"] = [
    (0, *REST),
    (7, 0, 89, 10, 35, -8, 14, 0, 11, 9, 10, -10, 30),
    (14, 0, 87, 12, 70, 6, 18, 0, 11, 9, 16, -16, 40),
    (21, 0, 89, 10, 35, -12, 10, 0, 11, 9, 8, -8, 30),
    (28, *REST),
]
# Contact reactions: a stumble keeps the feet, a fall banks to the ground.
CLIPS["AS_KicksStumble"] = [
    (0, *REST),
    (5, 8, 86, 24, 0, -10, 12, 0, 20, 14, 30, 20, 45),
    (11, 14, 80, 32, 8, 20, 10, 0, 28, 10, 40, 35, 60),
    (18, 8, 86, 20, 4, 0, 9, 0, 18, 9, 20, 15, 40),
    (28, *REST),
]
CLIPS["AS_KicksFall"] = [
    (0, *REST, 0, 0, 0),
    (6, 8, 82, 26, 0, -12, 14, 0, 20, 12, 35, 30, 50, 12, 0, 0),
    (14, 4, 90, 14, 0, -20, 13, 0, 12, 10, 50, 45, 55, 58, -18, 0),
    (22, 3, 91, 8, 0, -24, 12, 0, 9, 9, 40, 40, 50, 86, -50, 0),
    (44, 3, 91, 8, 0, -24, 12, 0, 9, 9, 38, 38, 48, 86, -50, 0),
    (56, -6, 64, 22, 0, -22, 10, 0, 22, 10, 20, 20, 32, 30, -6, 0),
    (66, *REST, 0, 0, 0),
]


def axis(x, y, z, degrees):
    angle = math.radians(degrees) / 2
    scale = math.sin(angle)
    return Q(x * scale, y * scale, z * scale, math.cos(angle))


def align(a, b):
    a, b = a / a.length(), b / b.length()
    c = a.cross(b)
    return Q(c.x, c.y, c.z, 1 + a.dot(b)).normalized()


def sample(keys, frame):
    # Cubic Hermite tangents keep the forward swing continuous through contact.
    for i, (a, b) in enumerate(zip(keys, keys[1:])):
        if frame <= b[0]:
            prev, nxt = keys[max(i - 1, 0)], keys[min(i + 2, len(keys) - 1)]
            span = b[0] - a[0]
            t = (frame - a[0]) / span
            def value(k):
                d = b[k] - a[k]
                m = (b[k] - prev[k]) * span / (b[0] - prev[0]) if (a[k]-prev[k])*d > 0 else 0
                n = (nxt[k] - a[k]) * span / (nxt[0] - a[0]) if (nxt[k]-b[k])*d > 0 else 0
                return a[k] + d*t*t*(3-2*t) + t*(1-t)*((1-t)*m-t*n)
            return [value(k) for k in range(1, len(a))]


def bake():
    parents, rest, world = {}, {}, {}
    for end in ('ball_r', 'ball_l', 'hand_r', 'hand_l', 'head', 'ik_foot_r', 'ik_foot_l'):
        parent = None
        for bone in reversed(LIB.find_bone_path_to_root(IDLE, end)):
            name = str(bone)
            parents[name] = parent
            rest[name] = LIB.get_bone_pose_for_frame(IDLE, bone, 0, False)
            world[name] = rest[name] * world[parent] if parent else rest[name]
            parent = name

    def pose(values, ready):
        y, z, lean, turn, ry, rz, pitch, ly, lz, left, right, spread = values[:12]
        roll, lift, extend = values[12:] or (0, 0, 0)
        result, cs = {}, {}
        for bone, parent in parents.items():
            local = rest[bone].copy()
            if bone == 'pelvis':
                local.translation = V(0, y, z)
                local.rotation = axis(0, 0, 1, turn) * local.rotation
            if bone.startswith('spine_'):
                local.rotation = cs[parent].rotation.inversed() * axis(1, 0, 0, -lean/5) * cs[parent].rotation * local.rotation
            if bone == 'neck_01':
                local.rotation = cs[parent].rotation.inversed() * axis(1, 0, 0, lean*0.6) * cs[parent].rotation * local.rotation
            result[bone] = local
            cs[bone] = local * cs[parent] if parent else local

        def orient(bone, rotation):
            result[bone].rotation = cs[parents[bone]].rotation.inversed() * rotation
            cs[bone] = result[bone] * cs[parents[bone]]

        def aim(bone, child, direction):
            initial = world[child].translation - world[bone].translation
            orient(bone, align(initial, direction) * world[bone].rotation)

        for side, sign, reach in [('_r', -1, right), ('_l', 1, left)]:
            thigh, calf, foot = 'thigh'+side, 'calf'+side, 'foot'+side
            # Solve the knee in the plane of the planted foot and the forward pole.
            target = V(-6, ry, rz) if sign < 0 else V(16, ly, lz)
            if ready:
                target.x = sign * 29
            delta = target - cs[thigh].translation
            length = delta.length()
            a, b = rest[calf].translation.length(), rest[foot].translation.length()
            d = min(length, a+b-0.05)
            along = (a*a - b*b + d*d) / (2*d)
            line = delta / length
            pole = V(sign*0.24, 1, 0)
            bend = pole - line * pole.dot(line)
            knee = line * along + bend * (math.sqrt(max(0, a*a-along*along)) / bend.length())
            aim(thigh, calf, knee)
            aim(calf, foot, line*d-knee)
            toe = world['ball'+side].translation - world[foot].translation
            yaw = math.degrees(math.atan2(toe.x, toe.y))
            orient(foot, axis(1, 0, 0, pitch if sign < 0 else 0) * axis(0, 0, 1, yaw) * world[foot].rotation)
            result['ik_foot'+side] = cs[foot] * cs['ik_foot_root'].inverse()

            arm, elbow, hand = 'upperarm'+side, 'lowerarm'+side, 'hand'+side
            swing = axis(1, 0, 0, reach) * axis(0, 1, 0, -sign*spread)
            for joint, child in [(arm, elbow), (elbow, hand)]:
                direction = world[child].translation - world[joint].translation
                swung = swing.rotate_vector(direction)
                if extend:
                    if ready:
                        target = V(.60*sign, .12, -.92) if joint == arm else V(.20*sign, .90, -.43)
                    elif roll:
                        target = V(-sign*0.18, .42, 1)
                    elif joint == arm:
                        target = V(.15*sign, .8, -.7)
                    else:
                        target = V(-.52*sign, 1, .32)
                    swung = swung / swung.length() * (1-extend) + target * extend
                aim(joint, child, swung)
        if roll:
            bank = axis(0, 1, 0, roll)
            pelvis = result['pelvis']
            pelvis.rotation = bank * pelvis.rotation
            pelvis.translation += V(0, 0, lift)
            for foot in ('ik_foot_l', 'ik_foot_r'):
                track = result[foot]
                track.translation = pelvis.translation + bank.rotate_vector(track.translation - V(0, y, z))
                track.rotation = bank * track.rotation
        return result

    factory = ue.AnimSequenceFactory()
    factory.set_editor_property('target_skeleton', IDLE.get_editor_property('skeleton'))
    factory.set_editor_property('preview_skeletal_mesh', ue.load_asset(BASE+'/Meshes/SKM_Manny_Simple'))
    for name, keys in CLIPS.items():
        # Um último quadro ímpar a 60 Hz não reamostra em 30 Hz e derruba o editor (ensure/assert em AnimSequence).
        if keys[-1][0] % 2:
            raise ValueError(name + ': o último quadro precisa ser par')
        frames = [pose(sample(keys, i), name == "AS_KicksReady") for i in range(keys[-1][0]+1)]
        path = FOLDER+'/'+name
        if ue.EditorAssetLibrary.does_asset_exist(path):
            asset = ue.load_asset(path)
        else:
            asset = ue.AssetToolsHelpers.get_asset_tools().create_asset(name, FOLDER, ue.AnimSequence, factory)
        controller = asset.controller
        controller.open_bracket(name, False)
        try:
            controller.remove_all_bone_tracks(False)
            controller.set_frame_rate(ue.FrameRate(FPS, 1), False)
            controller.set_number_of_frames(ue.FrameNumber(len(frames)-1), False)
            for bone in parents:
                track = [frame[bone] for frame in frames]
                controller.add_bone_curve(bone, False)
                if not controller.set_bone_track_keys(bone, [t.translation for t in track],
                        [t.rotation for t in track], [t.scale3d for t in track], False):
                    raise RuntimeError(bone)
        finally:
            controller.close_bracket(False)
        if not ue.EditorAssetLibrary.save_loaded_asset(asset, False):
            raise RuntimeError(path)
        ue.log('KICKS baked '+name)


if __name__ == '__main__':
    bake()
