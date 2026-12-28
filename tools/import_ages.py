"""Convert the three previews in 3 Girls.glb. Run with Python, NumPy and Pillow."""
import io, json, struct, sys
from pathlib import Path
import numpy as np
from PIL import Image

b=Path(sys.argv[1]).read_bytes()
e=20+int.from_bytes(b[12:16],'little')
j=json.loads(b[20:e])
def get(i):
 a=j['accessors'][i];v=j['bufferViews'][a['bufferView']]
 return np.frombuffer(b,'<f4' if a['type']!='SCALAR' else '<u4',a['count']*{'VEC2':2,'VEC3':3,'SCALAR':1}[a['type']],e+8+v.get('byteOffset',0)+a.get('byteOffset',0)).reshape(-1,2 if a['type']=='VEC2' else 3)

def colors(i):
    v=j['bufferViews'][3+(i%8)//4]
    buf=b[e+8+v['byteOffset']:][:v['byteLength']]
    image=np.asarray(Image.open(io.BytesIO(buf)).convert('RGB'))
    uv=get(i+2)%1
    return image[(uv[:,1]*image.shape[0]).astype(int),(uv[:,0]*image.shape[1]).astype(int)]

def aligned(i):
    p=np.vstack([get(i),get(i+4)]).astype(float)
    # Preview 3 has its scene transform baked into both meshes.
    if i==16:
        c,s=np.cos(.172),np.sin(.172)
        p=p@np.array([[-s,c,0],[0,0,-1],[-c,-s,0]])/.024532277
        p[:,0]-=(p[:,0].max()+p[:,0].min())/2
        p[:,1]-=np.median(p[2399:][abs(p[2399:,0])>16,1])+5.6
    scale=37.5/np.ptp(p[:,2])
    p[:,2]=(p[:,2].max()-p[:,2])*scale
    p[:,:2]*=scale
    return p

def bind(p,i):
    x,d,y=p.T
    side=np.sign(x)
    x=np.abs(x)
    # Unpose arms from each preview's shoulder and wrist landmarks.
    sx,sy,wx,wy={0:(3.03,29.4,10,23.1),8:(3.2,29.7,10.4,23.2),16:(3.05,28.3,9.65,22.9)}[i]
    radius=np.hypot(wx-sx,wy-sy)
    c,s=(wx-sx)/radius,(sy-wy)/radius
    length=c*(x-sx)-s*(y-sy)
    lateral=s*(x-sx)+c*(y-sy)
    w=np.clip((x-sx+.55)/1.8,0,1)*np.clip((y+1.4*x-30)/1.8,0,1)
    w[:2399]=0
    w=w*w*(3-2*w)
    z=-d-np.interp(y,[0,5,10,16,22,27,31,37],[2.46,2.55,1.94,1.52,1.64,1.95,2.02,2.1])
    z=z*(1-w)+(-d-(3.08 if i==16 else 2.72))*w
    x=x*(1-w)+(3.75+lateral)*w
    y=y*(1-w)+(28.5-length*(9.55 if i==16 else 10.5)/radius)*w
    bone=np.select([y>30,y>20,y>17.6,y>10,y>2.1],[7,4,33,36,37],38)
    bone[(bone>=36)&(side<0)]+=3
    bone=np.where(w>.24,np.select([y>23,y>17.8],[15,16],17)+6*(side<0),bone)
    bone[:2399]=10
    return np.column_stack((x*side,y,z)),bone

for i,name in [(16,'female16'),(0,'female'),(8,'female35')]:
    p,bones=bind(aligned(i),i)
    rgb=np.vstack([colors(i),colors(i+4)])
    faces=np.vstack([get(i+3),get(i+7)+2399])[:,::-1]
    assert len(p)==6421 and len(faces)==10680
    with (Path(sys.argv[2])/(name+'.bin')).open('wb') as out:
        out.write(struct.pack('>4sII',b'AG01',len(p),len(faces)))
        for v,bone,col in zip(p,bones,rgb):
            out.write(struct.pack('>hhhB3B',*np.rint(v*800).astype(int),bone,*col))
        for k,tri in enumerate(faces):
            part=1 if k<3824 else 2
            if i==16 and part==2 and 12<p[tri,1].mean()<29.8:
                part=3
            out.write(struct.pack('>HHHB',*tri,part))
    print(name,[(n,int((bones==n).sum())) for n in (4,7,15,16,17,36,37,38)],np.max(np.linalg.norm(p[faces]-p[np.roll(faces,1,1)],axis=2)))
