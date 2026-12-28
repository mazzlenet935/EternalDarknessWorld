"""blender -b -t 2 -P tools/import_man.py -- 'Hombre base.glb' assets/lowpoly/male.bin"""
import bpy, bmesh, json, struct, sys
from pathlib import Path
import numpy as np
src,dst=sys.argv[-2:]
data=Path(src).read_bytes()
end=20+int.from_bytes(data[12:16],"little")
doc=json.loads(data[20:end])
def read(i):
    a=doc["accessors"][i]
    v=doc["bufferViews"][a["bufferView"]]
    offset=end+8+v.get("byteOffset",0)+a.get("byteOffset",0)
    dtype,width={5126:("<f4",3),5125:("<u4",1)}[a["componentType"]]
    return np.frombuffer(data,dtype,a["count"]*width,offset).reshape(-1,3)
prim=doc["meshes"][0]["primitives"][0]
mesh=bpy.data.meshes.new("Hombre")
mesh.from_pydata(read(prim["attributes"]["POSITION"]).tolist(),[],read(prim["indices"]).tolist())
bm=bmesh.new()
bm.from_mesh(mesh)
bmesh.ops.remove_doubles(bm,verts=list(bm.verts),dist=.0002)
bm.to_mesh(mesh)
obj=bpy.data.objects.new("Hombre",mesh)
bpy.context.collection.objects.link(obj)
mod=obj.modifiers.new("Runtime","DECIMATE")
mod.ratio=11500/len(mesh.polygons)
mod.use_collapse_triangulate=True
mod.use_symmetry=True
dg=bpy.context.evaluated_depsgraph_get()
result=obj.evaluated_get(dg).data
result.calc_loop_triangles()
def bind(v):
    x,d,h=v
    side=1 if x>=0 else -1
    x=abs(x)
    y=np.interp(h,[21.426,29,61,83,93,118,127,143.577],[0,2.1,10,17.8,20,28.4,31.1,37.6])
    z=(d-np.interp(h,[21,43,61,85,100,118,130,144],[6.8,7,4.4,3.7,3.3,4.4,3.8,4.2]))*.305
    # Bring the open stance and relaxed arms onto the shared rest pivots.
    center=np.interp(h,[21,32,60,80,89],[12.7,11.7,9.3,7.5,6.4])
    px=x*.297-max(0,center*.297-1.8)*min(1,x/6)*min(1,max(0,(90-h)/10))
    w=np.clip((x-np.interp(h,[68,75,90,104,112,121],[18,15,13,10.7,9.8,9.4]))/2.8,0,1)
    if h<69:w=0
    w=w*w*(3-2*w)
    if w:
        axis=np.interp(h,[70,82,90,103,115,123],[20.3,20.3,19,16.3,13.6,12.5])
        px=px*(1-w)+(3.75+(x-axis)*.31)*w
        y=y*(1-w)+np.interp(h,[70,84,101,119,125],[14.2,17.8,23,28.5,30])*w
        z=z*(1-w)+(d-5.8)*.303*w
    if w>.35:bone=(15 if y>23 else 16 if y>17.8 else 17)+(6 if side<0 else 0)
    elif y>31.6:bone=10
    elif y>30 and px<1.8:bone=7
    elif y>20:bone=4
    elif y>17.8:bone=33
    else:bone=(36 if y>10 else 37 if y>2.1 else 38)+(3 if side<0 else 0)
    return (px*side,y,z),bone
verts=[bind(v.co) for v in result.vertices]
with open(dst,"wb") as out:
    out.write(struct.pack(">4sII",b"AG01",len(verts),len(result.loop_triangles)))
    for pos,bone in verts:out.write(struct.pack(">hhhB3B",*(round(v*800) for v in pos),bone,255,255,255))
    for tri in result.loop_triangles:
        idx=list(tri.vertices)[::-1]
        out.write(struct.pack(">HHHB",*idx,1 if all(verts[i][1]==10 for i in idx) else 2))
print(len(verts),len(result.loop_triangles))
