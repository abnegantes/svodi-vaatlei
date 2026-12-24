"""Run in the Unreal editor with VT_MUSIC_DIR set to a folder of approved WAV files."""
from pathlib import Path
import os, re
import unreal as u

folder = Path(os.environ['VT_MUSIC_DIR'])
names = {'thepyre': 'ThePyre', 'ambiment': 'Ambiment', 'ossuary1abeginning': 'Ossuary1'}
destination = '/Game/VT/Audio/Music'
lib = u.EditorAssetLibrary
files = {}
for path in folder.iterdir():
    if path.suffix.lower() != '.wav':
        continue
    key = re.sub('[^a-z0-9]', '', path.stem.lower().removeprefix('sw_vt_')).replace('kevinmacleod', '')
    name = names.get(key, 'Ossuary1' if key == 'ossuary1' else None)
    if not name:
        continue
    if name in files:
        raise ValueError(f'Multiple files for {name}')
    files[name] = path
if set(files) != set(names.values()):
    raise FileNotFoundError('Expected The Pyre, Ambiment and Ossuary 1 - A Beginning as WAV')
for theme, path in files.items():
    asset = 'SW_VT_' + theme
    target = destination + '/' + asset
    if not lib.does_asset_exist(target):
        task = u.AssetImportTask()
        for key, value in dict(filename=str(path), destination_path=destination, destination_name=asset,
                               automated=True, save=False, replace_existing=False).items():
            task.set_editor_property(key, value)
        u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    wave = lib.load_asset(target)
    if not isinstance(wave, u.SoundWave):
        raise RuntimeError(target)
    wave.set_editor_property('looping', True)
    if not lib.save_loaded_asset(wave, False):
        raise RuntimeError(target)
    u.log('VT_MUSIC_READY ' + target)
