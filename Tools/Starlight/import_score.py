"""Import the WAVs from render_score.cpp. Run with -AllowCommandletAudio -AudioMixer."""
from pathlib import Path
import unreal

root = Path(unreal.Paths.project_saved_dir()).resolve() / "StarlightSource" / "Score"
folder = "/Game/Starlight/Audio"
music = ["NightOrbit", "ServiceLights", "GlassGarden", "DynamoPulse"]
effects = ["IceBreak", "VineBreak", "AmberBreak", "StarlightReturn", "ResearchComplete", "CoreBloom"]
tools = unreal.AssetToolsHelpers.get_asset_tools()
for name in music + effects:
    task = unreal.AssetImportTask()
    task.filename = str(root / f"SW_{name}.wav")
    task.destination_path = folder
    task.automated = True
    task.replace_existing = True
    task.save = False
    tools.import_asset_tasks([task])
    wave = unreal.EditorAssetLibrary.load_asset(f"{folder}/SW_{name}")
    if not isinstance(wave, unreal.SoundWave) or not task.imported_object_paths:
        raise RuntimeError(f"Cannot load {name}")
    wave.set_editor_property("looping", name in music)
    wave.set_editor_property("compression_quality", 90)
    if not unreal.EditorAssetLibrary.save_loaded_asset(wave, False):
        raise RuntimeError(f"Cannot save {name}")
    unreal.log(f"STARLIGHT_AUDIO {name} looping={wave.get_editor_property('looping')}")
unreal.log("STARLIGHT_SCORE_OK")
