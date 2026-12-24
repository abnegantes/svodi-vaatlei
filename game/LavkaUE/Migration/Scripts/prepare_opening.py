"""Generate missing UI textures one at a time before loading the workshop."""
from pathlib import Path
import unreal as u
import os

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
art = Path(os.environ.get('VT_ART_ROOT', project.parents[1] / 'graphics-and-assets'))
ui = '/Game/VT/UI'
source = {'Title': art / 'start-screen/menu-aged-copper.png'}
for key in ('Menu0','Menu1'):
    source[key] = art / 'start-screen' / (key+'.png')
book = {'Book_'+row.split()[0]: art / 'ui/book' / (row.split()[0]+'.png')
        for row in Path(__file__).with_name('book_layers.txt').read_text().splitlines()}
if len(book)!=46:
    raise RuntimeError('Invalid book layers')
for key, sub in [('Art','without-text'), ('Text','with-text')]:
    for i in range(1,4):
        source[f'{key}{i:02}'] = art / 'intro-scenes' / sub / f'{i:02}.png'

about = art / 'start-screen/about'
source['AboutBackground'] = about / 'without-text/About-background.png'
for i in range(1,4):
    source[f'About{i}'] = about / 'with-text' / f'About-{i}.png'
buttons = {f'Back_Copper_RU_{state}': art / 'ui/buttons' / f'T_UI_Back_Copper_RU_{state}.png'
           for state in ('Normal','Hovered')}

buttons['Hint_Copper'] = art / 'ui/buttons/T_UI_Hint_Copper.png'
dialogue = {key: art / 'ui/dialogue' / f'T_VT_{key}.png' for key in ('DialoguePaper','DialogueInk')}
for key, png in {**source, **buttons, **book, **dialogue}.items():
    folder = ui + ('/Dialogue' if key in dialogue else '/Book' if key in book else '/Buttons' if key in buttons else '/Opening')
    name = 'T_VT_' + key
    target = folder + '/' + name
    # Refresh changed menu and first scene layers in existing checkouts.
    package = project / 'Content' / (target[6:] + '.uasset')
    refresh = key in dialogue or key in ('Hint_Copper','Title','Menu0','Menu1','Art01','Text01') or key in book
    if u.EditorAssetLibrary.does_asset_exist(target) and not (
            refresh and png.is_file() and png.stat().st_mtime_ns > package.stat().st_mtime_ns):
        continue
    if not png.is_file():
        raise FileNotFoundError(png)
    task = u.AssetImportTask()
    for field, value in dict(filename=str(png), destination_path=folder,
                             destination_name=name, automated=True,
                             replace_existing=refresh, replace_existing_settings=refresh, save=False).items():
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
