"""Development-only regeneration of this generated map. Do not run over manual edits."""
import runpy
import unreal
from pathlib import Path
if unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).is_in_play_in_editor():
    raise RuntimeError('Stop Play in Editor before rebuilding the opening.')
runpy.run_path(str(Path(__file__).with_name('build_opening.py')), init_globals={'REBUILD_OPENING': True})
