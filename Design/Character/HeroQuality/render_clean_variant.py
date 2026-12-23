"""Second review variant: fresh dyed rubber instead of dusty neutral fibres."""
import bpy,json,hashlib
from pathlib import Path
from mathutils import Vector
p=Path(__file__).resolve().parent
bpy.ops.wm.open_mainfile(filepath=str(p/'ElasticBandMan_HeroReview.blend'))
s=bpy.context.scene;hero=bpy.data.objects['Private original high-detail geometry']
m=hero.data.materials[0].copy();m.name='Clean coloured rubber study';hero.data.materials[0]=m
nt=m.node_tree;n=nt.nodes;links=nt.links;bs=n.get('Principled BSDF');tex=bs.inputs['Base Color'].links[0].from_node
im=bpy.data.images.load(str(p/'Hero_Clean_Rubber_8K.jpg'));im.scale(4096,4096);im.pack();tex.image=im
# Dark cavities must not get glossy specular highlights. Only visible band
# albedo receives the satin rubber finish.
v=n.new('ShaderNodeRGBToBW');links.new(tex.outputs['Color'],v.inputs[0])
mask=n.new('ShaderNodeMapRange');mask.clamp=True;mask.inputs['From Min'].default_value=.015;mask.inputs['From Max'].default_value=.12
links.new(v.outputs[0],mask.inputs['Value'])
rough=n.new('ShaderNodeMapRange');rough.clamp=True;rough.inputs['From Min'].default_value=.0;rough.inputs['From Max'].default_value=1.;rough.inputs['To Min'].default_value=.92;rough.inputs['To Max'].default_value=.44
links.new(mask.outputs['Result'],rough.inputs['Value']);links.new(rough.outputs['Result'],bs.inputs['Roughness'])
spec=n.new('ShaderNodeMath');spec.operation='MULTIPLY';spec.inputs[1].default_value=.24;links.new(mask.outputs['Result'],spec.inputs[0]);links.new(spec.outputs[0],bs.inputs['Specular IOR Level'])
bs.inputs['Coat Weight'].default_value=0.;bs.inputs['Metallic'].default_value=0.
for x in n:
 if x.type=='NORMAL_MAP':x.inputs['Strength'].default_value=.40
# Lower the white key/fill to reduce highlight washout; keep actual same pose.
for name in ['Large white key','Soft white fill','Shoulder rim','Overhead box']:
 bpy.data.lights[name].energy*=.80
s.view_settings.look='AgX - Medium High Contrast'
s.camera.location=(2.05,-6.9,2.1);s.camera.rotation_euler=(Vector((0,0,.98))-s.camera.location).to_track_quat('-Z','Y').to_euler();s.camera.data.ortho_scale=2.30
s.render.resolution_x=850;s.render.resolution_y=1060;s.cycles.samples=32
s.render.filepath=str(p/'04_clean_rubber.png')
bpy.ops.render.render(write_still=True)
s.camera.location=(.80,-5.8,1.92);s.camera.rotation_euler=(Vector((0,0,1.48))-s.camera.location).to_track_quat('-Z','Y').to_euler();s.camera.data.ortho_scale=1.05
s.render.resolution_x=950;s.render.resolution_y=950;s.cycles.samples=32
s.render.filepath=str(p/'05_clean_closeup.png');bpy.ops.render.render(write_still=True)
bpy.ops.wm.save_as_mainfile(filepath=str(p/'ElasticBandMan_CleanRubberReview.blend'),compress=True)
(p/'clean_review_receipt.json').write_text(json.dumps(dict(base='hero_review_receipt.json',texture_sha256=hashlib.sha256((p/'Hero_Clean_Rubber_8K.jpg').read_bytes()).hexdigest(),roughness_range=[.44,.92],metallic=0,coat=0,normal_strength=.40,review_only=True),indent=2))
