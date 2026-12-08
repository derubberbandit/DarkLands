"""Editor-only route check using the template's actual character movement.

Run with `py <path>` in the editor console. At the inscription, press E in
the game viewport. The remaining route is driven automatically. Results and
screenshots are written to Saved/OpeningVerification. No editor assets change.
"""
import unreal as u
import time
import math
import json
from pathlib import Path

out = Path(u.Paths.project_saved_dir()) / 'OpeningVerification'
out.mkdir(parents=True, exist_ok=True)
results = {'checks': [], 'status': 'running'}
phase = 'waiting_for_play'
phase_started = time.monotonic()
handle = None
controller = None
pawn = None
trigger = None
altar = None
targets = []


def record(name, passed, details=''):
    results['checks'].append({'check': name, 'passed': bool(passed), 'details': details})
    u.log('DARKLANDS_PLAYTEST: ' + name + ' = ' + str(passed) + ' ' + details)
    (out / 'results.json').write_text(json.dumps(results, indent=2))
    if not passed:
        raise RuntimeError(name + ': ' + details)


def prompt_text():
    return str(controller.get_displayed_prompt())


def capture(name):
    path = (out / (name + '.png')).as_posix()
    u.SystemLibrary.execute_console_command(pawn, 'HighResShot 1280x720 filename="' + path + '"')


def start_phase(name):
    global phase, phase_started
    phase = name
    phase_started = time.monotonic()
    results['phase'] = name
    (out / 'results.json').write_text(json.dumps(results, indent=2))


def walk_to(target):
    position = pawn.get_actor_location()
    dx, dy = target[0] - position.x, target[1] - position.y
    if math.hypot(dx, dy) < 35:
        return True
    controller.set_control_rotation(u.Rotator(pitch=-8, yaw=math.degrees(math.atan2(dy, dx)), roll=0))
    pawn.do_move(0.0, 1.0)
    return False


def tick(delta):
    global pawn, controller, trigger, altar, targets, handle
    try:
        elapsed = time.monotonic() - phase_started
        if phase == 'waiting_for_play':
            world = u.EditorLevelLibrary.get_game_world()
            if not world:
                if elapsed > 60: raise RuntimeError('PIE did not start.')
                return
            controller = u.GameplayStatics.get_player_controller(world, 0)
            pawn = u.GameplayStatics.get_player_pawn(world, 0) if controller else None
            if not pawn: return
            triggers = u.GameplayStatics.get_all_actors_of_class(world, u.load_class(None, '/Script/DarkLands.DarkLandsExteriorRevealTrigger'))
            altars = u.GameplayStatics.get_all_actors_of_class(world, u.load_class(None, '/Script/DarkLands.DarkLandsInspectableActor'))
            record('one reveal and one interactable', len(triggers) == 1 and len(altars) == 1)
            trigger, altar = triggers[0], altars[0]
            record('template character possessed', 'BP_OpeningCharacter' in pawn.get_class().get_name())
            record('skeletal mesh and animation instance', bool(pawn.mesh.get_skeletal_mesh_asset()) and bool(pawn.mesh.get_anim_instance()))
            record('reveal initially inactive', not trigger.get_editor_property('has_revealed'))
            start_phase('wake')
        elif phase == 'wake':
            if elapsed > 2.5:
                record('wake text displayed', 'remember my name' in prompt_text())
                record('movement not locked', not controller.is_move_input_ignored())
                capture('01-temple-wake')
                start_phase('to_inscription')
        elif phase == 'to_inscription':
            if walk_to((330, -140)):
                controller.set_control_rotation(u.Rotator(pitch=-5, yaw=-90, roll=0))
                start_phase('interaction')
                u.log('DARKLANDS_PLAYTEST: press E in the viewport to examine the inscription.')
            elif elapsed > 25: raise RuntimeError('Could not walk from spawn to the inscription.')
        elif phase == 'interaction':
            if 'sea takes your name' in prompt_text():
                record('E interaction displays inscription', True)
                capture('02-inscription')
                start_phase('read_inscription')
            elif elapsed > 180: raise RuntimeError('No inscription interaction detected.')
        elif phase == 'read_inscription' and elapsed > 7:
            record('interaction hint restored after response', 'Examine' in prompt_text())
            targets = [(650, 0), (1420, 0)]
            start_phase('to_exterior')
        elif phase == 'to_exterior':
            if targets and walk_to(targets[0]): targets.pop(0)
            if not targets:
                record('walked through doorway onto terrace', pawn.get_actor_location().x > 1350)
                record('exterior reveal fired', trigger.get_editor_property('has_revealed'))
                record('trigger disabled after first overlap', not trigger.trigger.get_generate_overlap_events())
                record('exterior prompt displayed', 'world is still here' in prompt_text())
                controller.set_control_rotation(u.Rotator(pitch=-5, yaw=-15, roll=0))
                start_phase('exterior_view')
            elif elapsed > 25: raise RuntimeError('Doorway or terrace route blocked.')
        elif phase == 'exterior_view' and elapsed > 3:
            capture('03-exterior-reveal')
            targets = [(1020, 0), (1450, 0)]
            start_phase('reenter_trigger')
        elif phase == 'reenter_trigger':
            if targets and walk_to(targets[0]): targets.pop(0)
            if not targets:
                record('re-entry remains consumed', trigger.get_editor_property('has_revealed') and not trigger.trigger.get_generate_overlap_events())
                targets = [(1450 + math.sin(j*.6)*210, 850+j*430) for j in range(11)]
                start_phase('forest_path')
            elif elapsed > 20: raise RuntimeError('Could not retrace doorway.')
        elif phase == 'forest_path':
            if targets and walk_to(targets[0]): targets.pop(0)
            if not targets:
                record('forest route walkable to end', pawn.get_actor_location().y > 5000)
                record('no fall through floor', pawn.get_actor_location().z > 75)
                capture('04-forest-path')
                results['status'] = 'passed'
                results['note'] = 'Keyboard E used at inscription; route driven through the template DoMove function. Restart checked separately.'
                (out / 'results.json').write_text(json.dumps(results, indent=2))
                u.log('DARKLANDS_PLAYTEST_SUCCESS')
                u.unregister_slate_post_tick_callback(handle)
                handle = None
            elif elapsed > 60: raise RuntimeError('Forest route blocked.')
    except Exception as error:
        results['status'] = 'failed'
        results['error'] = str(error)
        (out / 'results.json').write_text(json.dumps(results, indent=2))
        u.log_error('DARKLANDS_PLAYTEST_FAILED: ' + str(error))
        if handle:
            u.unregister_slate_post_tick_callback(handle)
            handle = None


handle = u.register_slate_post_tick_callback(tick)
if not u.get_editor_subsystem(u.LevelEditorSubsystem).is_in_play_in_editor():
    u.get_editor_subsystem(u.LevelEditorSubsystem).editor_request_begin_play()


