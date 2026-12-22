"""One texture at a time. Never replace an existing package on disk."""
from pathlib import Path
import os
import struct
import unreal as u

project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
ui = Path(os.environ.get("VT_ART_ROOT", project.parents[1] / "graphics-and-assets")) / "ui"
layers = project / "Migration/Scripts/treatment_layers.txt"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
settings = dict(compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,
                mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,
                never_stream=True, srgb=True, compression_no_alpha=False)


def prepare(key, source, width, height, alpha):
    path = "/Game/VT/UI/" + key
    created = not assets.does_asset_exist(path)
    if created:
        with (ui / source).open("rb") as png:
            header = png.read(26)
        if (header[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II", header[16:24]) != (width, height)
                or (alpha and header[25] not in (4, 6))):
            raise ValueError(source)
        folder, name = path.rsplit("/", 1)
        task = u.AssetImportTask()
        for prop, value in dict(filename=str(ui / source), destination_path=folder,
                                destination_name=name, automated=True,
                                replace_existing=False, save=False).items():
            task.set_editor_property(prop, value)
        tools.import_asset_tasks([task])
    tex = assets.load_asset(path)
    if not isinstance(tex, u.Texture2D):
        raise RuntimeError(path)
    if created:
        for prop, value in settings.items():
            tex.set_editor_property(prop, value)
        if not assets.save_loaded_asset(tex, False):
            raise RuntimeError("Save failed " + path)
    actual = (tex.blueprint_get_size_x(), tex.blueprint_get_size_y())
    if actual != (width, height):
        raise RuntimeError(f"{path} expected {width}x{height}, got {actual}")
    for prop, value in settings.items():
        if prop == "compression_no_alpha" and not alpha:
            continue
        if tex.get_editor_property(prop) != value:
            raise RuntimeError(f"{path} unexpected {prop}")
    u.log(f"VT_TREATMENT_LAYER {key} {width}x{height} alpha={alpha} new={int(created)}")
    return int(created)


total = added = 0
for line in layers.read_text(encoding="utf-8").splitlines():
    key, source, w, h, alpha = line.split()
    added += prepare(key, source, int(w), int(h), int(alpha))
    total += 1
    if total % 3 == 0:
        u.SystemLibrary.collect_garbage()
u.log(f"VT_TREATMENT_READY total={total} new={added}")
