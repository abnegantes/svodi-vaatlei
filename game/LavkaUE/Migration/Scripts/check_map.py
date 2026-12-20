import unreal as u
from pathlib import Path
level='/Game/VT/Maps/L_VT_Workshop'
file=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())) / 'VT/Maps/L_VT_Workshop.umap'
sub=u.get_editor_subsystem(u.LevelEditorSubsystem)
if not file.is_file() or not sub.load_level(level):
 raise RuntimeError('Missing workshop '+str(file))
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
if world.get_path_name().split('.')[0]!=level:raise RuntimeError(world.get_path_name())
E=u.EditorAssetLibrary
for name in ['GameInstance','GameMode','PlayerController','CameraPawn']:
 if not E.load_blueprint_class('/Game/VT/Framework/BP_VT_'+name):raise RuntimeError(name)
mode=u.get_default_object(E.load_blueprint_class('/Game/VT/Framework/BP_VT_GameMode'))
for key,name in [('player_controller_class','BP_VT_PlayerController_C'),('default_pawn_class','BP_VT_CameraPawn_C')]:
 if mode.get_editor_property(key).get_name()!=name:raise RuntimeError(key)
pc=u.get_default_object(mode.get_editor_property('player_controller_class'))
if pc.get_editor_property('input_mapping').get_name()!='IMC_VT_MouseKeyboard' or pc.get_editor_property('root_widget_class').get_name()!='WBP_VT_Root_C':raise RuntimeError('Input or root')
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
if sum(isinstance(a,u.PlayerStart) for a in actors)!=1:raise RuntimeError('PlayerStart')
u.log('LAVKA_VERIFIED '+world.get_path_name()+' '+u.SystemLibrary.get_engine_version())
