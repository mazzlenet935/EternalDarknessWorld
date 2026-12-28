"""Convert the five meshes of Mujer Base.glb to EDW bind space. Requires numpy."""
import json
import struct
import sys
from pathlib import Path
import numpy as np

data = Path(sys.argv[1]).read_bytes()
assert data[:4] == b"glTF"
end = 20 + int.from_bytes(data[12:16], "little")
doc = json.loads(data[20:end])
assert [m["name"] for m in doc["materials"]] == ["Skin","Lashes","Mouth","ScleraTeeth","Eyes"]

def read(index):
    a = doc["accessors"][index]
    view = doc["bufferViews"][a["bufferView"]]
    offset = end + 8 + view.get("byteOffset",0) + a.get("byteOffset",0)
    dtype, width = {5126:("<f4",3),5123:("<u2",1)}[a["componentType"]]
    return np.frombuffer(data,dtype,a["count"]*width,offset).reshape(-1,3)

def bind(point):
    # The asset is Z-up with its nose facing -Y. EDW uses Y-up, -Z forward.
    x, depth, h = map(float,point)
    side = 1 if x >= 0 else -1
    x = abs(x)
    y = (h-.00305)*15.61
    z = depth*15.61
    arm = x>.165 and h>1.31 and h<1.958
    if arm:
        # Rotate the A-pose around each shoulder. Blend only across the socket.
        w = np.clip((x-.165)/.086,0.,1.) * np.clip((h-1.55)/.18,0.,1.) if x<.251 else 1.
        w = w*w*(3-2*w)
        dx,dy = x-.202,h-1.857
        along = .845*dx-.535*dy
        radius = .535*dx+.845*dy
        # Correct the slight inward curve of the forearm and the wrist.
        center = np.interp(along,[0,.35,.61,.88],[0,-.002,.022,.02])
        px = 3.75+(radius-center)*15.61
        py = 28.5-along*15.61
        z -= w*np.interp(along,[0,.39,.67,.84],[.22,.50,.24,0])
        pos = (1-w)*x*15.61+w*px
        y = (1-w)*y+w*py
        if w>.28:
            return (side*pos,y,z),(15 if y>23 else 16 if y>17.8 else 17)+(6 if side<0 else 0)
        x = pos/15.61
    if y>31.4: bone=10
    elif y>30 and x<.105: bone=7
    elif y>20: bone=4
    elif y>17.65: bone=33
    else: bone=(36 if y>10 else 37 if y>2.1 else 38)+(3 if side<0 else 0)
    return (side*x*15.61,y,z),bone

vertices = {}
faces = []
for mesh in doc["meshes"]:
    prim, = mesh["primitives"]
    mat = prim["material"]
    points = read(prim["attributes"]["POSITION"])
    # Reversing the triangle compensates for the axis exchange.
    for tri in read(prim["indices"]):
        ids = []
        for idx in tri[::-1]:
            key = (mat,tuple(points[idx]))
            ids.append(vertices.setdefault(key,len(vertices)))
        faces.append((*ids,mat))
with Path(sys.argv[2]).open("wb") as out:
    out.write(struct.pack(">4sII",b"MB01",len(vertices),len(faces)))
    for _,point in vertices:
        pos,bone = bind(point)
        out.write(struct.pack(">hhhB",*(round(v*800) for v in pos),bone))
    for face in faces:
        out.write(struct.pack(">HHHB",*face))
print(len(vertices),len(faces))
