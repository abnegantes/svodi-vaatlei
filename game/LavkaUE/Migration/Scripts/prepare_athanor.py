"""Import only missing Athanor and evening UI layers."""
from pathlib import Path
import os
import unreal as u
project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
ui = Path(os.environ.get("VT_ART_ROOT",project.parents[1]/"graphics-and-assets"))/"ui"
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
def load(folder,name,png):
    path = folder + "/" + name
    if assets.does_asset_exist(path):
        return
    if not png.is_file():
        raise FileNotFoundError(png)
    task = u.AssetImportTask()
    for prop, val in dict(filename=str(png),destination_path=folder,destination_name=name,
                          automated=True,replace_existing=False,save=False).items():
        task.set_editor_property(prop,val)
    tools.import_asset_tasks([task])
    tex = assets.load_asset(path)
    if not isinstance(tex,u.Texture2D):
        raise RuntimeError(path)
    tex.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("mip_gen_settings",u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
    tex.set_editor_property("never_stream",True)
    tex.set_editor_property("srgb",True)
    if not assets.save_loaded_asset(tex,False):
        raise RuntimeError(path)

layers = project / "Migration/Scripts/athanor_layers.txt"
for key in layers.read_text(encoding="utf-8").split():
    load("/Game/VT/UI/Athanor", "T_VT_Athanor_" + key, ui / "athanor" / (key + ".png"))
for line in layers.with_name("offering_layers.txt").read_text(encoding="utf-8").splitlines():
    target, source = line.split()
    folder, name = target.split("/")
    load("/Game/VT/UI/" + folder, name, ui / source)
u.log("VT_ATHANOR_READY")
