"""Optional non-identifying bas-relief geometry, local only. --check tests pure mesh."""
from math import exp
import sys
def mesh64():
    vertices=[];uv=[];tri=[]
    for j in range(64):
        v=j/63
        for i in range(64):
            u=i/63;x=2*u-1.;z=2*v-1.
            face=exp(-((x/.29)**2+((z-.22)/.33)**2))
            hair=exp(-((x/.36)**2+((z-.56)/.20)**2))
            shoulder=exp(-((x/.70)**2+((z+.50)/.28)**2))
            nose=exp(-((x/.10)**2+((z-.24)/.12)**2))
            edge=(1-x*x)*(1-z*z)
            # West is -X. Positive relief height protrudes toward viewers.
            d=edge*(2.25*face+1.35*hair+1.75*shoulder+.67*nose)
            vertices.append((-d,130*(u-.5),130*(v-.5)));uv.append((u,1-v))
    for j in range(63):
        for i in range(63):
            a=j*64+i;b=a+1;c=a+64;d=c+1
            tri.extend(((a,c,b),(b,c,d)))
    return vertices,uv,tri

def build(u,e,folder):
    pos,uv,tri=mesh64()
    buf=u.GeometryScriptSimpleMeshBuffers()
    for k,v in (("vertices",[u.Vector(*p) for p in pos]),("uv0",[u.Vector2D(*p) for p in uv]),("triangles",[u.IntVector(*p) for p in tri])):
        buf.set_editor_property(k,v)
    dm=u.DynamicMesh();u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm,buf)
    assert dm.get_triangle_count()==len(tri)
    opts=u.GeometryScriptCreateNewStaticMeshAssetOptions()
    opts.set_editor_property("enable_collision",False)
    opts.set_editor_property("enable_recompute_normals",True)
    opts.set_editor_property("enable_recompute_tangents",True)
    path=folder+"/SM_PrivateDesignerShallowRelief"
    assert not e.does_asset_exist(path)
    mesh,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,path,opts)
    assert mesh and e.save_loaded_asset(mesh,False)
    return mesh

if "--check" in sys.argv:
    p,u,faces=mesh64()
    assert len(p)==4096 and len(faces)==7938 and 1.5<-min(x for x,_,_ in p)<4.
    assert all(abs(p[i][0])<1e-9 for i in range(len(p)) if i%64 in (0,63) or i//64 in (0,63))
    for a,b,c in faces:
        ay,az=p[a][1:];by,bz=p[b][1:];cy,cz=p[c][1:]
        assert (by-ay)*(cz-az)-(bz-az)*(cy-ay)<0
    assert u[0]==(0.,1.) and u[-1]==(1.,0.)
    print("4096 vertices, 7938 west-wound triangles, fixed UV orientation and bounded depth.")
