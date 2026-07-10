import os
import unreal


PROJECT_DIR = unreal.Paths.project_dir()
SOURCE_DIR = os.path.join(PROJECT_DIR, "tmp", "audio_import", "extracted", "Audio")
DESTINATION = "/Game/Audio/Kenney"

SELECTED_FILES = [
    "computerNoise_000.ogg",
    "doorClose_000.ogg",
    "doorOpen_000.ogg",
    "engineCircular_000.ogg",
    "explosionCrunch_004.ogg",
    "forceField_000.ogg",
    "forceField_002.ogg",
    "forceField_004.ogg",
    "impactMetal_002.ogg",
    "impactMetal_004.ogg",
    "laserLarge_002.ogg",
    "laserSmall_002.ogg",
    "lowFrequency_explosion_000.ogg",
    "lowFrequency_explosion_001.ogg",
    "spaceEngineLarge_000.ogg",
    "spaceEngineSmall_000.ogg",
    "spaceEngineSmall_001.ogg",
    "thrusterFire_000.ogg",
]

LOOPING_ASSETS = {
    "computerNoise_000",
    "engineCircular_000",
    "spaceEngineLarge_000",
    "spaceEngineSmall_000",
    "spaceEngineSmall_001",
}


def import_audio():
    tasks = []
    for filename in SELECTED_FILES:
        source = os.path.join(SOURCE_DIR, filename)
        if not os.path.isfile(source):
            raise RuntimeError(f"Missing Kenney source file: {source}")
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", source)
        task.set_editor_property("destination_path", DESTINATION)
        task.set_editor_property("automated", True)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("save", True)
        tasks.append(task)

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

    imported = []
    for filename in SELECTED_FILES:
        asset_name = os.path.splitext(filename)[0]
        asset_path = f"{DESTINATION}/{asset_name}"
        sound = unreal.EditorAssetLibrary.load_asset(asset_path)
        if not sound:
            raise RuntimeError(f"Unreal did not create {asset_path}")
        if asset_name in LOOPING_ASSETS:
            sound.set_editor_property("looping", True)
        try:
            sound.set_editor_property("compression_quality", 72)
        except Exception:
            pass
        unreal.EditorAssetLibrary.save_loaded_asset(sound, only_if_is_dirty=False)
        imported.append(asset_path)

    unreal.log(f"Imported {len(imported)} Kenney CC0 audio assets: {', '.join(imported)}")


import_audio()
