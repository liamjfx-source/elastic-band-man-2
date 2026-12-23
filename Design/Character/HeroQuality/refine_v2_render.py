import bpy, json, hashlib
from pathlib import Path
from mathutils import Vector
p=Path(__file__).resolve().parent
bpy.ops.wm.open_mainfile(filepath=str(p/'ElasticBandMan_CleanRubberReview.blend'))
s=bpy.context.scene
hero=bpy.data.objects['Private original high-detail geometry']
m=hero.data.materials[0];bs=m.node_tree.nodes.get('Principled BSDF')
tex=bs.inputs['Base Color'].links[0].from_node
im=bpy.data.images.load(str(p/'Hero_Clean_Rubber_V2_8K.jpg'));im.scale(4096,4096);im.pack();tex.image=im
s.render.resolution_x=950;s.render.resolution_y=950;s.cycles.samples=30
s.render.filepath=str(p/'Elastic-Band-Man-Final-Closeup.png')
bpy.ops.render.render(write_still=True)
s.camera.location=(2.05,-6.9,2.1);s.camera.rotation_euler=(Vector((0,0,.98))-s.camera.location).to_track_quat('-Z','Y').to_euler();s.camera.data.ortho_scale=2.30
s.render.resolution_x=850;s.render.resolution_y=1060;s.cycles.samples=30
s.render.filepath=str(p/'Elastic-Band-Man-Final-Full.png');bpy.ops.render.render(write_still=True)
bpy.ops.wm.save_as_mainfile(filepath=str(p/'ElasticBandMan_HeroQualityCandidate.blend'),compress=True)
(p/'final_review_receipt.json').write_text(json.dumps(dict(base='hero_review_receipt.json',texture_sha256=hashlib.sha256((p/'Hero_Clean_Rubber_V2_8K.jpg').read_bytes()).hexdigest(),roughness_range=[.44,.92],metallic=0,coat=0,normal_strength=.40,review_only=True),indent=2))
