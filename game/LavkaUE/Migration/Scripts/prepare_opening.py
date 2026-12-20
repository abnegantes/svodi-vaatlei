"""Generate missing UI textures one at a time before loading the workshop."""
from pathlib import Path
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
art = project.parents[1] / 'graphics-and-assets'
folder = '/Game/VT/UI/Opening'
source = {'Title': art / 'start-screen/menu-aged-copper.png'}
for key, sub in [('Art','without-text'), ('Text','with-text')]:
    for i in range(1,4):
        source[f'{key}{i:02}'] = art / 'intro-scenes' / sub / f'{i:02}.png'

for key, png in source.items():
    name = 'T_VT_' + key
    target = folder + '/' + name
    if u.EditorAssetLibrary.does_asset_exist(target):
        continue
    if not png.is_file():
        raise FileNotFoundError(png)
    task = u.AssetImportTask()
    for field, value in dict(filename=str(png), destination_path=folder,
                             destination_name=name, automated=True,
                             replace_existing=False, save=False).items():
        task.set_editor_property(field, value)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    tex = u.EditorAssetLibrary.load_asset(target)
    if not isinstance(tex, u.Texture2D):
        raise RuntimeError(f'Import failed: {png} -> {target}')
    tex.set_editor_property('compression_settings', u.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property('mip_gen_settings', u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property('never_stream', True)
    tex.set_editor_property('srgb', True)
    if not u.EditorAssetLibrary.save_loaded_asset(tex, False):
        raise RuntimeError(target)
u.log('VT_OPENING_READY')
