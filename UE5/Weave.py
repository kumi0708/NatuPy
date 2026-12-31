"""Run with UE Python to rebuild the cloth material from the viewer shader."""
from pathlib import Path
import unreal as u

L = u.MaterialEditingLibrary
path = '/Game/Studio/M_Knit'
m = u.load_asset(path)
if m:
    L.delete_all_material_expressions(m)
else:
    m = u.AssetToolsHelpers.get_asset_tools().create_asset('M_Knit','/Game/Studio',u.Material,u.MaterialFactoryNew())

def node(cls,x,y):
    return L.create_material_expression(m,cls,x,y)

v = node(u.MaterialExpressionVertexColor,-850,0)
uv = node(u.MaterialExpressionTextureCoordinate,-850,250)
source = (Path(__file__).resolve().parent.parent/'examples/viewer/chest.js').read_text(encoding='utf8')
shader = source[source.index('float u=abs(cloth.x)'):source.index('if(!gl_FrontFacing)')]
for old,new in [('vec2','float2'),('vec3','float3'),('mix(','lerp('),('fract(','frac('),('atan(f.y,f.x)','atan2(f.y,f.x)'),('float3(.008)','float3(.008,.008,.008)')]:
    shader=shader.replace(old,new)
shader = """
float styleId=round(Tint.r*5.);
if(styleId==4.)return float3(.48,.091,.155);
if(styleId==5.)return float3(0,0,0);
float2 loadState=float2(Tint.g,Tint.b*2.-1.);
float2 cloth=Coord;
""" + shader + """
return c*(1.+clamp(ridge*170.,-.12,.12));
"""

def output(code,prop,y,scalar=False):
    c=node(u.MaterialExpressionCustom,-360,y)
    c.set_editor_property('code',code)
    if scalar:
        c.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
    args=[]
    for name in ['Tint','Coord']:
        arg=u.CustomInput()
        arg.set_editor_property('input_name',name)
        args.append(arg)
    c.set_editor_property('inputs',args)
    assert L.connect_material_expressions(v,'',c,'Tint')
    assert L.connect_material_expressions(uv,'',c,'Coord')
    assert L.connect_material_property(c,'',prop)

output(shader,u.MaterialProperty.MP_BASE_COLOR,0)
output('float id=round(Tint.r*5.); return id==0?.51:id==1?.78:id==2?.45:id==3?.93:id==4?.42:1.;',u.MaterialProperty.MP_ROUGHNESS,300,True)
output('return Tint.r>.95 ? lerp(float3(.008,.015,.022),float3(.055,.087,.11),exp(-dot(Coord,Coord)*3.)) : float3(0,0,0);',u.MaterialProperty.MP_EMISSIVE_COLOR,570)
m.set_editor_property('two_sided',True)
assert u.EditorAssetLibrary.save_loaded_asset(m,False)
