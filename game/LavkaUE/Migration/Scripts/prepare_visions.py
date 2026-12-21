"""Build only missing vision textures from the shared artwork."""
from pathlib import Path
import os
import unreal as u
project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
cards = Path(os.environ.get("VT_ART_ROOT",project.parents[1]/"graphics-and-assets"))/"ui/visions/cards"
folder = "/Game/VT/UI/Visions"
tools = u.AssetToolsHelpers.get_asset_tools()
assets = u.EditorAssetLibrary
for day in range(1,4):
    for kind in (("Image",) if day == 1 else ("Image","Principle","Operation")):
        key = f"Day{day:02d}_{kind}"
        name = "T_VT_Vision_" + key
        path = folder + "/" + name
        if assets.does_asset_exist(path):
            continue
        png = cards / (key+".png")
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
u.log("VT_VISIONS_READY")
