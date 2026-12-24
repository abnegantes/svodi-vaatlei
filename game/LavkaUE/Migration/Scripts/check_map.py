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
menu_class=pc.get_editor_property('main_menu_class')
if not menu_class or menu_class.get_name()!='WBP_VT_MainMenu_C':raise RuntimeError('MainMenuClass')
menu=u.get_default_object(menu_class)
for key,name in [('title_material','M_VT_KromkaMenu'),('ink_material','M_VT_InkReveal')]:
 if menu.get_editor_property(key).get_name()!=name:raise RuntimeError(key)
for key,expected in [('illustrations',['Art01','Art02','Art03']),('captions',['Text01','Text02','Text03']),('choices',['Menu0','Menu1'])]:
 if [tex.get_name() for tex in menu.get_editor_property(key)]!=['T_VT_'+n for n in expected]:raise RuntimeError(key)
layers=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())) / 'Migration/Scripts/athanor_layers.txt'
book=layers.with_name('book_layers.txt').read_text().splitlines()
if len(book)!=46 or len({row.split()[0] for row in book})!=46:raise RuntimeError('Book manifest')
for row in book+['Title 1672 940','Menu0 1600 1120','Menu1 1600 1120']:
 key,w,h=row.split()
 path='/Game/VT/UI/'+('Book/T_VT_Book_' if row in book else 'Opening/T_VT_')+key
 tex=E.load_asset(path)
 if not isinstance(tex,u.Texture2D) or (tex.blueprint_get_size_x(),tex.blueprint_get_size_y())!=(int(w),int(h)):
  raise RuntimeError(path)
u.log('VT_BOOK_MENU_ART_OK')
athanor=layers.read_text(encoding='utf-8').split()
if len(set(athanor))!=22 or len(athanor)!=22:raise RuntimeError('Invalid Athanor layer list')
for line in layers.with_name("offering_layers.txt").read_text(encoding="utf-8").splitlines():
 target, source = line.split()
 path='/Game/VT/UI/'+target
 if not isinstance(E.load_asset(path),u.Texture2D):raise RuntimeError(path)
treatment=layers.with_name("treatment_layers.txt").read_text(encoding="utf-8").splitlines()
if len(treatment)!=32 or len({row.split()[0] for row in treatment})!=32:
 raise RuntimeError("Invalid treatment layer list")
for row in treatment:
 target,source,w,h,alpha=row.split()
 path='/Game/VT/UI/'+target
 tex=E.load_asset(path)
 if not isinstance(tex,u.Texture2D) or (tex.blueprint_get_size_x(),tex.blueprint_get_size_y())!=(int(w),int(h)):
  raise RuntimeError(path)
for folder, names in [('Dialogue',['DialoguePaper','DialogueInk']),
                      ('Opening',['Title','AboutBackground','About1','About2','About3']),
                      ('Grace',[f'GraceEye_{n:02d}' for n in range(16)]), ('Buttons',['Hint_Copper','Back_Copper_RU_Normal','Back_Copper_RU_Hovered','Continue_Copper_RU_Normal','Continue_Copper_RU_Hovered','FinishDemo_Copper_RU_Normal','FinishDemo_Copper_RU_Hovered']),
                      ('Athanor',['Athanor_'+key for key in athanor]),
                      ('Endings',['Ending_NoAnswer','Ending_IncompleteSequence','Ending_FirstChapter','Ending_Detachment'])]:
 for name in names:
  path=f'/Game/VT/UI/{folder}/T_VT_{name}'
  if not isinstance(E.load_asset(path),u.Texture2D):raise RuntimeError(path)
for name in ['Tomas','Biruta','Lloys','Vaclav','Kaspar','Ruta','Miklash']:
 path=f'/Game/VT/Art/Characters/{name}/T_VT_{name}'
 if not isinstance(E.load_asset(path),u.Texture2D):raise RuntimeError(path)
for name in ['M_VT_DoorGlow','M_VT_PropGlow','M_VT_VisitorWindow']:
 path='/Game/VT/Art/Characters/'+name
 if not isinstance(E.load_asset(path),u.Material):raise RuntimeError(path)
for day in range(1,4):
 for kind in (("Image",) if day==1 else ("Image","Principle","Operation")):
  path=f"/Game/VT/UI/Visions/T_VT_Vision_Day{day:02d}_{kind}"
  if not isinstance(E.load_asset(path),u.Texture2D):raise RuntimeError(path)
ribbons=file.parents[2]/'Movies/VT/Vaatlah-Ribbons-Gentle.mp4'
if not ribbons.is_file() or ribbons.stat().st_size<1024:raise RuntimeError(str(ribbons))
movie=file.parents[2]/'Movies/VT/Kromka-Wind.mp4'
if not movie.is_file() or movie.stat().st_size<1024:raise RuntimeError(str(movie))
actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
if sum(isinstance(a,u.PlayerStart) for a in actors)!=1:raise RuntimeError('PlayerStart')
labels={a.get_actor_label():a for a in actors}
if labels['VT_FX_Dust'].get_component_by_class(u.StaticMeshComponent).get_editor_property('visible'):raise RuntimeError('Dust')
if labels['VT_WorkshopGrade'].get_editor_property('priority')!=20:raise RuntimeError('Grade')
for name in ['Window_Soft','Window_Slant','Pendant_Key_Left','Pendant_Key_Right']:
 light=labels['VT_'+name].get_component_by_class(u.LightComponent)
 if not light.get_editor_property('cast_shadows') or light.get_editor_property('intensity')<=0:raise RuntimeError(name)
for font in ['FF_VT_CormorantGaramond_SemiBold.ttf','FF_VT_PTSerif_Regular.ttf','FF_VT_MarckScript_Regular.ttf']:
 path=file.parents[1]/'UI/Fonts'/font
 if not path.is_file() or path.stat().st_size==0:raise RuntimeError(str(path))
clips='Knock 06_Click 07_Page 08_Error 10_Door 14_Glass 15_Ignition 16_Bubbling 17_Ready 18_Finding 19_Heal 21_Residue'.split()
clips.extend('04_Wind 11_Open 11_Close 13_Vine 20_Fade 22_Reveal PaperUnroll PaperRoll'.split())
clips.extend('12_Prop%02d'%i for i in range(1,14))
for key in clips:
 sound=E.load_asset('/Game/VT/Audio/SFX/SW_VT_'+key)
 if not isinstance(sound,u.SoundWave) or sound.get_editor_property('looping')!=(key=='04_Wind'):
  raise RuntimeError('Invalid SoundWave or loop setting: '+key)
u.log('VT_SFX_OK 32 effects plus knock')
# Check the runtime table against real inspectable actors, without a second tag list.
import re
bindings=(file.parents[3]/'Plugins/LavkaView/Source/LavkaView/VTPropAudio.h').read_text()
rows=re.findall(r'\{TEXT\("([^"]+)"\),(\d+),(\d+),([\d.]+)f\}',bindings)
tags={tag for tag,lift,put,pitch in rows}
if len(rows)!=33 or len(tags)!=33 or any(not(1<=int(x)<=13) for row in rows for x in row[1:3]):
 raise RuntimeError('Invalid prop sound table')
journals=[actor for actor in actors if actor.actor_has_tag('LV_Journal')]
if len(journals)!=1 or journals[0].actor_has_tag('LV_Inspect') or not journals[0].actor_has_tag('Item_top_book_3441'):
 raise RuntimeError('Expected a single fixed journal on the near stack')
if not any(m and m.get_name()=='M_VT_JournalCover' for m in journals[0].static_mesh_component.get_materials()):
 raise RuntimeError('Missing journal cover')
seen=set()
for actor in actors:
 if not actor.actor_has_tag('LV_Inspect'):continue
 matches=tags.intersection(str(t) for t in actor.get_editor_property('tags'))
 if len(matches)!=1:raise RuntimeError('Audio binding: '+actor.get_actor_label())
 seen.update(matches)
if tags!=seen:raise RuntimeError('Unused prop sounds: '+str(tags-seen))
u.log('VT_PROP_AUDIO_OK 33')
voice_class=E.load_asset('/Game/VT/Audio/VO/SC_VT_Voice')
if not isinstance(voice_class,u.SoundClass):raise RuntimeError('Missing dialogue sound class')
voice_paths=E.list_assets('/Game/VT/Audio/VO',recursive=False,include_folder=False)
voice_count=0
for path in voice_paths:
 if not path.split('/')[-1].startswith('VO_'):continue
 line=E.load_asset(path)
 if not isinstance(line,u.SoundWave) or line.get_editor_property('looping') or line.get_editor_property('sound_class_object')!=voice_class or line.get_editor_property('duration')<=0:
  raise RuntimeError('Invalid dialogue audio: '+path)
 voice_count+=1
if voice_count!=46:raise RuntimeError('Expected 46 dialogue lines, found '+str(voice_count))
u.log('VT_VO_ASSETS_OK 46')
for key,duration in [('ThePyre',233.40),('Ambiment',1372.87),('Ossuary1',188.06)]:
 track=E.load_asset('/Game/VT/Audio/Music/SW_VT_'+key)
 if not isinstance(track,u.SoundWave) or not track.get_editor_property('looping') or abs(track.get_editor_property('duration')-duration)>.1 or track.get_editor_property('sound_class_object')==voice_class:
  raise RuntimeError('Invalid music: '+key)
u.log('VT_MUSIC_ASSETS_OK 3')
registry=u.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous(['/Game/VT'],True)
options=u.AssetRegistryDependencyOptions(include_hard_package_references=True,include_soft_package_references=True)
packages={str(x.package_name) for x in registry.get_assets_by_path('/Game/VT',recursive=True)}
missing=set()
for package in packages:
 for dep in registry.get_dependencies(package,options) or []:
  name=str(dep)
  if name.startswith('/Game/') and name not in packages:
   missing.add((package,name))
u.log('VT_GRAPH '+str(len(packages))+' packages '+str(len(missing))+' missing '+str(sorted(missing)[:6]))
if missing:raise RuntimeError(str(sorted(missing)[:6]))
u.log('LAVKA_VERIFIED '+world.get_path_name()+' '+u.SystemLibrary.get_engine_version())
