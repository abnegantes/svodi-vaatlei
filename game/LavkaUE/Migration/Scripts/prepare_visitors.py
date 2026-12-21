"""Generate seven UI sprites and three unlit world materials, sequentially."""
from pathlib import Path
import os
import unreal as u
project = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
art = Path(os.environ.get('VT_ART_ROOT',project.parents[1]/'graphics-and-assets'))/'characters/waist-up'
base='/Game/VT/Art/Characters/'
tools=u.AssetToolsHelpers.get_asset_tools()
E=u.EditorAssetLibrary
M=u.MaterialEditingLibrary
def setp(obj,**fields):
    for k,v in fields.items():obj.set_editor_property(k,v)
    return obj
for key in ('Tomas','Biruta','Lloys','Vaclav','Kaspar','Ruta','Miklash'):
    folder=base+key
    name='T_VT_'+key
    path=folder+'/'+name
    if E.does_asset_exist(path):continue
    png=art/(key+'.png')
    if not png.is_file():raise FileNotFoundError(png)
    task=setp(u.AssetImportTask(),filename=str(png),destination_path=folder,destination_name=name,automated=True,replace_existing=False,save=False)
    tools.import_asset_tasks([task])
    tex=E.load_asset(path)
    assert isinstance(tex,u.Texture2D),path
    setp(tex,compression_settings=u.TextureCompressionSettings.TC_EDITOR_ICON,mip_gen_settings=u.TextureMipGenSettings.TMGS_NO_MIPMAPS,never_stream=True,srgb=True)
    assert E.save_loaded_asset(tex,False)
    u.log('VT imported '+key)
for name in ['M_VT_VisitorWindow','M_VT_DoorGlow','M_VT_PropGlow']:
    # Refresh the generated graphs when the material recipe changes.
    if E.does_asset_exist(base+name):
        m=E.load_asset(base+name)
        M.delete_all_material_expressions(m)
    else:
        m=tools.create_asset(name,base.rstrip('/'),u.Material,u.MaterialFactoryNew())
    sprite=name.endswith('Window')
    setp(m,two_sided=True,shading_model=u.MaterialShadingModel.MSM_UNLIT,blend_mode=u.BlendMode.BLEND_MASKED if sprite else u.BlendMode.BLEND_ADDITIVE)
    def node(kind,x,y,**props):
        return setp(M.create_material_expression(m,getattr(u,'MaterialExpression'+kind),x,y),**props)
    if sprite:
        tex=node('TextureSampleParameter2D',-500,0,texture=E.load_asset(base+'Tomas/T_VT_Tomas'),parameter_name='Guest',sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        rim=node('TextureSampleParameter2D',-610,270,texture=E.load_asset(base+'Tomas/T_VT_Tomas'),parameter_name='GuestRim',sampler_type=u.MaterialSamplerType.SAMPLERTYPE_COLOR)
        pins={'Pigment':(tex,'RGB'),'Edge':(rim,'A'),
              'Hover':(node('ScalarParameter',-600,610,parameter_name='GuestHover',default_value=0.0),''),
              'Coords':(node('TextureCoordinate',-600,760),''),
              'Seconds':(node('Time',-600,890),'')}
        code = '''float luma=dot(Pigment,float3(.2126,.7152,.0722));
float3 baseColor=lerp(luma.xxx,Pigment,.88)*float3(1.48,1.56,1.63)+float3(.005,.007,.010);
float phase=Coords.y*10.+Coords.x*4.-Seconds*.68;
float drift=sin(phase+.62*sin(12.*Coords.x+.37*Seconds));
float veil=exp(-3.3*drift*drift);
float flow=.77+.17*drift+.11*sin(8.*Coords.x-3.*Coords.y+.51*Seconds);
float copper=Edge*(.19+.095*veil)*flow+.009+.018*veil;
return baseColor+float3(1.,.405,.167)*Hover*copper;'''
        daylight=node('Custom',-220,0,inputs=[setp(u.CustomInput(),input_name=k) for k in pins],code=code,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
        for k,(src,out) in pins.items():
            assert M.connect_material_expressions(src,out,daylight,k)
        assert M.connect_material_property(daylight,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
        assert M.connect_material_property(tex,'A',u.MaterialProperty.MP_OPACITY_MASK)
    else:
        clock=node('Time',-900,280)
        if name=='M_VT_DoorGlow':
            pins={'Coords':node('TextureCoordinate',-900,0)}
            code="""float x=(Coords.x-.5)*1.44;
float h=(1.-Coords.y)*2.65;
float y=h-1.6;
float dist=length(float2(x,max(0.,y)))-.5;
float phase=3.5*h+2.7*x-.67*Seconds;
float drift=.013*sin(phase)+.008*sin(6.7*x+1.6*h+.45*Seconds);
float band=(dist-drift)/(.063+.012*cos(phase));
float haze=.145*exp(-band*band)+.047*exp(-.24*band*band);
float flow=.77+.17*sin(phase)+.11*sin(8.*x-1.3*h+.51*Seconds);
return float3(1.,.405,.167)*haze*flow*smoothstep(.0,.18,h)*(1.-smoothstep(.59,.714,abs(x)));"""
        else:
            pins={'Point':node('WorldPosition',-900,-300),'Surface':node('PixelNormalWS',-900,-100),'ViewRay':node('CameraVectorWS',-900,80)}
            code="""float grazing=1.-saturate(abs(dot(Surface,ViewRay)));
float k=dot(Point,float3(.072,.086,.14))-.68*Seconds;
float wave=sin(k+.73*sin(.126*Point.y-.38*Seconds)+.52*cos(.095*Point.z+.34*Seconds));
float veil=exp(-3.3*wave*wave);
float rim=smoothstep(.06,.97,grazing);
return float3(1.,.405,.167)*(.022+.065*veil+.125*rim)*(.80+.18*cos(.54*k));"""
        pins['Seconds']=clock
        glow=node('Custom',-350,0,inputs=[setp(u.CustomInput(),input_name=k) for k in pins],code=code,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
        for k,src in pins.items():
            assert M.connect_material_expressions(src,'',glow,k)
        assert M.connect_material_property(glow,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
        alpha=node('Constant',-280,230,r=1.0)
        assert M.connect_material_property(alpha,'',u.MaterialProperty.MP_OPACITY)
    M.recompile_material(m)
    assert E.save_loaded_asset(m,False)
u.log('VT_VISITORS_READY')
