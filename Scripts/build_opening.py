"""Author the opening with Unreal's editor API. Run only with the editor closed.

UnrealEditor-Cmd.exe DarkLands.uproject -run=pythonscript -script=<this file>
Pass -RebuildOpening explicitly to replace an existing generated map.
Template assets remain at their original package paths so dependencies resolve.
"""
import math
import random
import unreal as u

ROOT = '/Game/DarkLands'
MAP = ROOT + '/Maps/L_OpeningTemple'
assets = u.AssetToolsHelpers.get_asset_tools()
actors = u.get_editor_subsystem(u.EditorActorSubsystem)
levels = u.get_editor_subsystem(u.LevelEditorSubsystem)
rng = random.Random(731)


def load(path):
    value = u.load_asset(path)
    if not value:
        raise RuntimeError('Required asset missing: ' + path)
    return value


def blueprint(name, parent):
    path = ROOT + '/Blueprints/' + name
    result = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else None
    if not result:
        factory = u.BlueprintFactory()
        factory.set_editor_property('parent_class', parent)
        result = assets.create_asset(name, ROOT + '/Blueprints', u.Blueprint, factory)
    u.BlueprintEditorLibrary.compile_blueprint(result)
    return result


def save_blueprint(bp):
    u.BlueprintEditorLibrary.compile_blueprint(bp)
    u.EditorAssetLibrary.save_loaded_asset(bp)
    return bp.generated_class()


def material(name, dark, light, roughness=0.85, scale=0.009, metallic=0.0):
    path = ROOT + '/Environment/Materials/' + name
    existing = u.load_asset(path) if u.EditorAssetLibrary.does_asset_exist(path) else None
    if existing and not globals().get('REFRESH_MATERIALS', False):
        return existing
    mat = existing or assets.create_asset(name, ROOT + '/Environment/Materials', u.Material, u.MaterialFactoryNew())
    edit = u.MaterialEditingLibrary
    if existing:
        edit.delete_all_material_expressions(mat)
    def node(cls, x, y):
        return edit.create_material_expression(mat, cls, x, y)
    a = node(u.MaterialExpressionConstant3Vector, -600, 0)
    a.set_editor_property('constant', u.LinearColor(*dark, 1))
    b = node(u.MaterialExpressionConstant3Vector, -600, 150)
    b.set_editor_property('constant', u.LinearColor(*light, 1))
    noise = node(u.MaterialExpressionNoise, -600, 300)
    noise.set_editor_property('scale', scale)
    noise.set_editor_property('levels', 2)
    noise.set_editor_property('output_min', 0.0)
    noise.set_editor_property('output_max', 1.0)
    blend = node(u.MaterialExpressionLinearInterpolate, -200, 80)
    edit.connect_material_expressions(a, '', blend, 'A')
    edit.connect_material_expressions(b, '', blend, 'B')
    edit.connect_material_expressions(noise, '', blend, 'Alpha')
    edit.connect_material_property(blend, '', u.MaterialProperty.MP_BASE_COLOR)
    rough = node(u.MaterialExpressionConstant, -200, 260)
    rough.set_editor_property('r', roughness)
    edit.connect_material_property(rough, '', u.MaterialProperty.MP_ROUGHNESS)
    metal = node(u.MaterialExpressionConstant, -200, 360)
    metal.set_editor_property('r', metallic)
    edit.connect_material_property(metal, '', u.MaterialProperty.MP_METALLIC)
    edit.recompile_material(mat)
    u.EditorAssetLibrary.save_loaded_asset(mat)
    return mat


def spawn(cls, name, location, rotation=(0, 0, 0), folder='Opening'):
    actor = actors.spawn_actor_from_class(cls, u.Vector(*location), u.Rotator(pitch=rotation[0], yaw=rotation[1], roll=rotation[2]))
    if not actor:
        raise RuntimeError('Could not spawn ' + name)
    actor.set_actor_label(name)
    actor.set_folder_path(folder)
    return actor


meshes = {name: load('/Engine/BasicShapes/' + name) for name in ['Cube', 'Cylinder', 'Cone', 'Sphere', 'Plane']}


def shape(name, position, size, mat, kind='Cube', rotation=(0, 0, 0), collision=True, folder='Opening/Temple'):
    actor = spawn(u.StaticMeshActor, name, position, rotation, folder)
    comp = actor.static_mesh_component
    comp.set_static_mesh(meshes[kind])
    comp.set_material(0, mat)
    comp.set_mobility(u.ComponentMobility.STATIC)
    comp.set_collision_profile_name('BlockAll' if collision else 'NoCollision')
    actor.set_actor_scale3d(u.Vector(*(v / 100 for v in size)))
    return actor


if u.EditorAssetLibrary.does_asset_exist(MAP) and '-RebuildOpening' not in u.SystemLibrary.get_command_line() and not globals().get('REBUILD_OPENING', False):
    raise RuntimeError('Opening map exists. Back it up and pass -RebuildOpening to intentionally regenerate it.')

# Resolve and compile the actual Epic template character before creating a scene.
template_bp = load('/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter')
u.BlueprintEditorLibrary.compile_blueprint(template_bp)
u.EditorAssetLibrary.save_loaded_asset(template_bp)
character_bp = blueprint('BP_OpeningCharacter', template_bp.generated_class())
character_default = u.get_default_object(character_bp.generated_class())
character_default.character_movement.set_editor_property('max_walk_speed', 340.0)
character_class = save_blueprint(character_bp)

controller_bp = blueprint('BP_OpeningPlayerController', u.load_class(None, '/Script/DarkLands.DarkLandsPlayerController'))
controller_default = u.get_default_object(controller_bp.generated_class())
controller_default.set_editor_property('default_mapping_contexts', [load('/Game/Input/IMC_Default'), load('/Game/Input/IMC_MouseLook')])
controller_class = save_blueprint(controller_bp)

game_mode_bp = blueprint('BP_OpeningGameMode', u.load_class(None, '/Script/DarkLands.DarkLandsGameModeBase'))
game_mode_default = u.get_default_object(game_mode_bp.generated_class())
game_mode_default.set_editor_property('default_pawn_class', character_class)
game_mode_default.set_editor_property('player_controller_class', controller_class)
game_mode_class = save_blueprint(game_mode_bp)

# Compile the template's animation Blueprint and check all imported /Game dependencies.
for path in u.EditorAssetLibrary.list_assets('/Game/Characters', recursive=True, include_folder=False):
    if '/ABP_' in path:
        animation = load(path)
        u.BlueprintEditorLibrary.compile_blueprint(animation)
        u.EditorAssetLibrary.save_loaded_asset(animation)
registry = u.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous(['/Game/Characters', '/Game/Input', '/Game/ThirdPerson'], True)
missing = set()
for root in ['/Game/Characters', '/Game/Input', '/Game/ThirdPerson']:
    for data in registry.get_assets_by_path(root, recursive=True):
        # Template rigs retain optional preview/Sequencer references that are not
        # part of a playable character. Validate actual hard package dependencies.
        options = u.AssetRegistryDependencyOptions(include_soft_package_references=False, include_hard_package_references=True)
        for dependency in registry.get_dependencies(data.package_name, options):
            path = str(dependency)
            if path.startswith('/Game/') and not u.EditorAssetLibrary.does_asset_exist(path):
                missing.add(path)
if missing:
    raise RuntimeError('Missing migrated dependencies: ' + ', '.join(sorted(missing)))
u.log('DARKLANDS: template Blueprints compiled and imported asset dependencies resolved.')

stone = material('M_TempleStone', (0.12, 0.145, 0.14), (0.18, 0.20, 0.18), scale=0.045)
trim = material('M_CarvedStone', (0.22, 0.23, 0.19), (0.29, 0.30, 0.25), scale=0.06)
rock = material('M_CoastalRock', (0.10, 0.15, 0.17), (0.26, 0.31, 0.28), scale=0.002)
earth = material('M_ForestEarth', (0.075, 0.10, 0.055), (0.20, 0.23, 0.11), scale=0.007)
path_mat = material('M_Path', (0.20, 0.18, 0.11), (0.38, 0.33, 0.21), scale=0.008)
bark = material('M_Bark', (0.045, 0.052, 0.035), (0.16, 0.13, 0.07), scale=0.02)
pine = material('M_Pine', (0.015, 0.06, 0.045), (0.10, 0.20, 0.10), scale=0.008)
moss = material('M_Moss', (0.055, 0.09, 0.025), (0.20, 0.26, 0.06), scale=0.015)
water = material('M_Sea', (0.025, 0.115, 0.14), (0.10, 0.29, 0.29), 0.23, 0.0007, 0.28)

if u.EditorAssetLibrary.does_asset_exist(MAP):
    if not levels.load_level(MAP):
        raise RuntimeError('Could not load opening map for explicit regeneration.')
    for generated in actors.get_all_level_actors():
        if str(generated.get_folder_path()).startswith('Opening'):
            actors.destroy_actor(generated)
elif not levels.new_level(MAP):
    raise RuntimeError('Could not create opening map.')
world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode', game_mode_class)

# A small playable headland sits above an entirely decorative coastline.
shape('Headland foundation', (250, 600, -260), (3600, 3300, 520), rock, folder='Opening/Coast')
shape('Temple floor', (0, 0, -22), (1900, 1500, 44), stone)
for x in range(-750, 850, 200):
    for y in range(-550, 650, 200):
        shape('Worn floor slab', (x, y, 4), (196, 196, 8), trim if rng.random() < 0.22 else stone)

# Masonry blocks give the ruin readable silhouette, depth, and broken upper edges.
for row in range(5):
    z = 66 + row * 130
    for x in range(-800, 1000, 200):
        for side in [-1, 1]:
            if row == 4 and rng.random() < 0.30:
                continue
            shape('Temple side masonry', (x, side * 760, z), (194, 110, 125), stone)
    for y in range(-600, 800, 200):
        shape('Temple back masonry', (-950, y, z), (110, 194, 125), stone)
        if abs(y) >= 300 or row >= 3:
            shape('Temple exit masonry', (950, y, z), (130, 194, 125), stone)

# Framed 4m doorway, a broken roof, and four pillars.
for y in [-270, 270]:
    shape('Door pier', (950, y, 190), (175, 140, 380), trim)
    shape('Door plinth', (950, y, 25), (215, 180, 50), trim)
shape('Door lintel', (950, 0, 410), (175, 680, 90), trim)
for x in [-550, 500]:
    for y in [-490, 490]:
        shape('Column base', (x, y, 28), (180, 180, 56), trim)
        shape('Ancient column', (x, y, 300), (105, 105, 520), stone, 'Cylinder')
        shape('Column capital', (x, y, 576), (180, 180, 70), trim)
shape('Surviving roof west', (-650, 0, 655), (650, 1650, 100), stone)
shape('Surviving roof east', (760, 0, 655), (450, 1650, 100), stone)
for y in [-660, 660]:
    shape('Ruin cornice', (100, y, 625), (1250, 180, 95), trim)
for i in range(24):
    x, y = rng.uniform(-780, 750), rng.choice([-1, 1]) * rng.uniform(580, 665)
    shape('Fallen masonry', (x, y, rng.uniform(20, 45)), (rng.uniform(55, 110), rng.uniform(45, 80), rng.uniform(35, 75)), stone,
          rotation=(rng.uniform(-20, 20), rng.uniform(0, 180), rng.uniform(-15, 15)))

# The inscription is the only interactable object.
shape('Inscription pedestal', (330, -340, 40), (160, 150, 80), trim)
altar = spawn(u.load_class(None, '/Script/DarkLands.DarkLandsInspectableActor'), 'Weathered inscription - E to examine', (330, -340, 125), folder='Opening/Gameplay')
altar.mesh.set_static_mesh(meshes['Cube'])
altar.mesh.set_material(0, trim)
altar.mesh.set_relative_scale3d(u.Vector(1.30, 0.85, 0.95))
# Three thin inlays suggest worn writing without another text UI.
for z, width in [(148, 88), (127, 66), (107, 78)]:
    shape('Worn inscription mark', (330, -296, z), (width, 2, 3), moss, collision=False)

# Wide terrace with low ruined parapets; invisible outer guards prevent prototype falls.
shape('Cliff terrace', (1650, 0, -18), (1300, 1700, 36), stone, folder='Opening/Terrace')
for x in [1150, 1450, 1750, 2050]:
    shape('Terrace sea parapet', (x, -830, 64), (285, 90, 128), trim, folder='Opening/Terrace')
for y in [-600, -300, 0, 300, 600]:
    shape('Broken overlook parapet', (2290, y, 65), (85, 280, 130), stone, folder='Opening/Terrace')

reveal = spawn(u.load_class(None, '/Script/DarkLands.DarkLandsExteriorRevealTrigger'), 'Exterior reveal - once per play', (1260, 0, 180), folder='Opening/Gameplay')
reveal.trigger.set_box_extent(u.Vector(90, 550, 220))

# Path runs north into a small grove; the sea remains on the player's right.
shape('Wooded ledge', (1400, 3100, -80), (2200, 5600, 160), earth, folder='Opening/Forest')
for j in range(11):
    y = 850 + j * 430
    x = 1450 + math.sin(j * 0.6) * 210
    shape('Forest path', (x, y, 6), (430, 500, 12), path_mat, rotation=(0, math.cos(j * 0.6) * -10, 0), folder='Opening/Forest')
    for side in [-1, 1]:
        tx = x + side * rng.uniform(420, 820)
        ty = y + rng.uniform(-160, 160)
        height = rng.uniform(680, 1150)
        shape('Pine trunk', (tx, ty, height * .37), (55, 55, height * .74), bark, 'Cylinder', folder='Opening/Forest')
        for tier, fraction in enumerate([.40, .61, .80]):
            width = (1.0 - tier * .18) * rng.uniform(400, 520)
            shape('Pine canopy', (tx, ty, height * fraction), (width, width, height * .58), pine, 'Cone', collision=False, folder='Opening/Forest')
        shape('Fern bank', (tx + 100, ty, 25), (190, 160, 70), moss, 'Sphere', collision=False, folder='Opening/Forest')

# Natural end of the short route, without a second gameplay trigger.
shape('Fallen tree - end of prototype trail', (1450, 5420, 90), (200, 200, 1100), bark, 'Cylinder', rotation=(0, 0, 90), folder='Opening/Forest')
shape('Trail end rock', (850, 5530, 170), (600, 630, 400), rock, 'Sphere', folder='Opening/Forest')
end_note = spawn(u.TextRenderActor, 'End of opening marker', (1450, 5270, 210), (0, -90, 0), 'Opening/Gameplay')
end_note.text_render.set_text('The trail continues...\nEnd of opening prototype')
end_note.text_render.set_world_size(23)
end_note.text_render.set_text_render_color(u.Color(207, 204, 167, 255))
end_note.text_render.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)

# Decorative coast: sea, layered rock stacks, and distant forest silhouettes.
shape('Sea', (15000, 0, -1300), (150000, 150000, 1), water, 'Plane', collision=False, folder='Opening/Coast')
for i in range(22):
    y = -2200 + i * 410
    x = 2350 + math.sin(i * .6) * 200
    shape('Coastal cliff face', (x, y, -1000), (rng.uniform(700, 1100), rng.uniform(700, 1100), rng.uniform(1400, 1700)), rock, 'Sphere',
          rotation=(rng.uniform(-12, 12), rng.uniform(0, 180), rng.uniform(-15, 15)), collision=False, folder='Opening/Coast')
for i in range(10):
    x, y = rng.uniform(7500, 17000), rng.uniform(-14000, 15000)
    height = rng.uniform(1800, 4500)
    shape('Distant sea stack', (x, y, -1400 + height * .28), (rng.uniform(1600, 4200), rng.uniform(1800, 4800), height), rock, 'Sphere',
          rotation=(rng.uniform(-15, 15), rng.uniform(0, 180), rng.uniform(-12, 12)), collision=False, folder='Opening/Coast')

for name, pos, size in [
    ('Sea edge guard', (2500, 2600, 400), (100, 6600, 1000)),
    ('West forest guard', (280, 3250, 400), (100, 5350, 1000)),
    ('North forest guard', (1400, 5700, 400), (2400, 100, 1000)),
    ('South terrace guard', (1700, -890, 400), (1550, 100, 1000)),
]:
    barrier = shape(name, pos, size, rock, folder='Opening/Boundaries')
    barrier.set_actor_hidden_in_game(True)
    barrier.static_mesh_component.set_editor_property('cast_shadow', False)

spawn(u.PlayerStart, 'Wake position', (-520, 0, 112), (-8, 0, 0), 'Opening/Gameplay')
sun = spawn(u.DirectionalLight, 'Low coastal sun', (0, 0, 2500), (-24, -35, 0), 'Opening/Lighting')
sun.light_component.set_mobility(u.ComponentMobility.MOVABLE)
sun.light_component.set_editor_property('intensity', 20000.0)
sun.light_component.set_editor_property('light_color', u.Color(255, 220, 166, 255))
sun.light_component.set_editor_property('atmosphere_sun_light', True)
spawn(u.SkyAtmosphere, 'Coastal atmosphere', (0, 0, -1300), folder='Opening/Lighting')
sky = spawn(u.SkyLight, 'Sky fill', (0, 0, 2000), folder='Opening/Lighting')
sky.light_component.set_mobility(u.ComponentMobility.MOVABLE)
sky.light_component.set_editor_property('real_time_capture', True)
sky.light_component.set_editor_property('intensity', 1.0)
fog = spawn(u.ExponentialHeightFog, 'Sea haze', (0, 0, -600), folder='Opening/Lighting')
fog.component.set_editor_property('fog_density', 0.012)
fog.component.set_editor_property('fog_height_falloff', 0.15)
fog.component.set_editor_property('fog_inscattering_luminance', u.LinearColor(.34, .48, .54, 1))
fog.component.set_editor_property('start_distance', 1500.0)

fill = spawn(u.PointLight, 'Soft temple bounce', (-200, 0, 420), folder='Opening/Lighting')
fill.light_component.set_mobility(u.ComponentMobility.MOVABLE)
fill.light_component.set_editor_property('intensity', 12000.0)
fill.light_component.set_editor_property('attenuation_radius', 1350.0)
fill.light_component.set_editor_property('light_color', u.Color(176, 203, 208, 255))
fill.light_component.set_editor_property('cast_shadows', False)

post = spawn(u.PostProcessVolume, 'Opening exposure and grade', (0, 0, 0), folder='Opening/Lighting')
post.set_editor_property('unbound', True)
settings = post.get_editor_property('settings')
for key, value in {
    'override_auto_exposure_min_brightness': True, 'auto_exposure_min_brightness': 6.0,
    'override_auto_exposure_max_brightness': True, 'auto_exposure_max_brightness': 13.0,
    'override_auto_exposure_bias': True, 'auto_exposure_bias': 0.0,
    'override_auto_exposure_speed_up': True, 'auto_exposure_speed_up': 3.0,
    'override_auto_exposure_speed_down': True, 'auto_exposure_speed_down': 1.5,
    'override_vignette_intensity': True, 'vignette_intensity': 0.3,
    'override_motion_blur_amount': True, 'motion_blur_amount': 0.0,
}.items():
    settings.set_editor_property(key, value)
post.set_editor_property('settings', settings)

u.get_editor_subsystem(u.UnrealEditorSubsystem).set_level_viewport_camera_info(u.Vector(-740, 0, 240), u.Rotator(pitch=-9, yaw=0, roll=0))
if not levels.save_current_level():
    raise RuntimeError('Could not save opening level.')
u.EditorAssetLibrary.save_directory(ROOT, only_if_is_dirty=False, recursive=True)
u.log('DARKLANDS_OPENING_BUILD_SUCCESS: ' + MAP + ' | actors=' + str(len(actors.get_all_level_actors())))

