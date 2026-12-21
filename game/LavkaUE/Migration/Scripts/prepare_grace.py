"""Import the labelled Grace Eye states, one texture at a time."""
from pathlib import Path
import os
import unreal as u
project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
source = Path(os.environ.get("VT_ART_ROOT", project.parents[1] / "graphics-and-assets")) / "ui/grace-eye/with-text"
folder = "/Game/VT/UI/Grace"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
for value in range(16):
    key = f"GraceEye_{value:02d}"
    name = "T_VT_" + key
    path = folder + "/" + name
    if not assets.does_asset_exist(path):
        png = source / (key + ".png")
        if not png.is_file():
            raise FileNotFoundError(png)
        task = u.AssetImportTask()
        for field, data in dict(filename=str(png), destination_path=folder, destination_name=name,
                                automated=True, replace_existing=False, save=False).items():
            task.set_editor_property(field, data)
        tools.import_asset_tasks([task])
        tex = assets.load_asset(path)
        assert isinstance(tex,u.Texture2D),path
        tex.set_editor_property("compression_settings",u.TextureCompressionSettings.TC_EDITOR_ICON)
        tex.set_editor_property("mip_gen_settings",u.TextureMipGenSettings.TMGS_NO_MIPMAPS)
        tex.set_editor_property("never_stream",True)
        tex.set_editor_property("srgb",True)
        assert assets.save_loaded_asset(tex,False)
        u.log("VT Grace imported "+name)
u.log("VT_GRACE_READY")
