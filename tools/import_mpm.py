"""Offline V68 MorePlayerModels -> native ECC triangles. Requires NumPy and Pillow."""
import io,json,struct,sys,zipfile,re
from pathlib import Path
import numpy as np
from PIL import Image

z=zipfile.ZipFile(sys.argv[1])
root='assets/moreplayermodels/parts/'
out=Path(sys.argv[2])
names={
'accessories':'CARCAJ ESPALDA|MOCHILA|MOCHILA 1|MOCHILA 2|CAPARAZON|CARCAJ CADERA',
'arms':'GARRAS|GARRA IZQ|GARRA DER|BRAZOS CABALLERO|BRAZO CAB IZQ|BRAZO CAB DER|BRAZOS SAMURAI|BRAZO SAM IZQ|BRAZO SAM DER',
'body':'PECTORAL 1|PECTORAL 2|PECTORAL 3|ALETA|ALETA LARGA|FALDA|COLA|AVE|VACA|DRAGON|PEZ|ZORRO|CABALLO|LAGARTO|ROEDOR|ARDILLA|DOBLE|ANGEL|HADA|GRANDES|MONARCA|SEGADOR|REPTIL',
'hats':'VAQUERO|DONCELLA|HONGO 1|HONGO 2|HELICE|COPA|BRUJA|BRUJA 2|BRUJA 3|BRUJA 4',
'head':'BARBA|BARBA TRENZA|BARBA LARGA|PERILLA|CONEJO|VACA|RATON|LONG|PONYTAIL|STYLED|THIN|CRESTA 1|CRESTA 2|PICO|HOCICO CONEJO|HOCICO GRANDE|HOCICO MEDIO|HOCICO PEQ',
'horns':'ASTA ATRAS|ASTA FRENTE|ASTA CIERVO|CUERNO TORO|CUERNO VACA|CUERNO DEMONIO|CUERNO DEM IZQ|CUERNO DEM DER',
'legs':'PIERNA CAB IZQ|PIERNAS CAB|PIERNA CAB DER|PATAS AVE|DIGITIGRADO|EQUINO|IZQ|SIRENA|NAGA|NINGUNA|DER|ARACNIDO|PIERNA SAM IZQ|PIERNAS SAM|PIERNA SAM DER'}
def rotate(p,r,center=(0,0,0)):
    p=p-center
    for angle,(a,b) in zip(np.radians(r),[(1,2),(2,0),(0,1)]):
        c,s=np.cos(angle),np.sin(angle)
        p[:,[a,b]]=p[:,[a,b]]@np.array([[c,s],[-s,c]])
    return p+center

def surface(points,uv,size,flip=False,solid=False):
    # Merge equal horizontal runs while retaining alpha cutouts and pixel art.
    a,b,c=points
    width,height=size
    nx,ny=[max(1,round(q)) for q in size]
    if solid or image is None:
        pixels=Image.new('RGBA',(1,1),(232,232,232,255));nx=ny=1
    else:
        x,y=uv;u,v=image.width/tw,image.height/th
        pixels=image.crop((round(x*u),round(y*v),max(round(x*u)+1,round((x+width)*u)),max(round(y*v)+1,round((y+height)*v)))).resize((nx,ny),Image.Resampling.NEAREST)
        if flip:pixels=pixels.transpose(Image.Transpose.FLIP_LEFT_RIGHT)
    du=(b-a)/nx;dv=(c-a)/ny
    for j in range(ny):
        i=0
        while i<nx:
            col=pixels.getpixel((i,j));end=i+1
            while end<nx and pixels.getpixel((end,j))==col:end+=1
            if col[3]>32:
                p=a+du*i+dv*j;q=p+du*(end-i)
                rgb=col[:3]
                if slot==4:rgb=(max(rgb),)*3
                faces.append((np.array([p,q,q+dv,p+dv]),rgb,side))
            i=end

def bedrock(g):
    global side
    bones={p['name']:p for p in g['bones']}
    for bone in g['bones']:
        chain=[];p=bone
        while p and p not in chain:
            chain.append(p);p=bones.get(p.get('parent'))
        for cube in bone.get('cubes',[]):
            w,h,d=cube['size'][:3];pad=cube.get('inflate',0)
            u,v=cube['uv'];x,y,l=cube['origin']
            side=1 if x+w/2>=0 else -1
            if folder in ("arms","legs") and "armor" in key:side=1 if "left" in chain[-1]["name"].lower() else -1
            points=np.array([[x-pad+i*(w+2*pad),y-pad+j*(h+2*pad),l-pad+k*(d+2*pad)] for k in (0,1) for j in (0,1) for i in (0,1)],float)
            for part in [cube]+chain:
                if 'rotation' in part:points=rotate(points,np.array(part['rotation'])*[-1,1,-1],part.get('pivot',[0]*3))
            points=rotate(points,j.get('rotate',[0]*3))*j.get('scale',[1]*3)
            mirror=cube.get('mirror',bone.get('mirror',False))
            for indices,uv,size in [([6,2,4],(u,v+d),(d,h)),([2,3,0],(u+d,v+d),(w,h)),([3,7,1],(u+d+w,v+d),(d,h)),([7,6,5],(u+2*d+w,v+d),(w,h)),([6,7,2],(u+d,v),(w,d)),([0,1,4],(u+d+w,v),(w,d))]:
                if min(size)>0:surface(points[indices],uv,size,mirror,'white_noise' in tex)

def simple(r):
    global side
    parts={q['name']:q for q in r['parts'] if 'name' in q}
    for part in r['parts']:
        if part.get('empty'):continue
        w,h=part['part_size'][:2]
        direction=part.get('direction','north')
        axis={'north':(0,1),'south':(0,1),'east':(2,1),'west':(2,1),'up':(0,2),'down':(0,2)}[direction]
        pts=np.zeros((3,3));pts[1,axis[0]]=w;pts[2,axis[1]]=h
        q=part;chain=[]
        while q and q not in chain:
            chain.append(q)
            pts=(pts+q.get('rotate_offset',[0]*3))*q.get('scale',[1]*3)
            pts=rotate(pts,q.get('rotate',[0]*3))+q.get('translate',[0]*3)
            q=parts.get(q.get('parent'))
        side=-1 if 'right' in part.get('parent','') else 1
        pts=rotate(pts,j.get('rotate',[0]*3))*[1,-1,1]
        surface(pts,part['texture_position'],[w,h],part.get('mirror',False))
def category(k):
    if k.startswith('mohawk'):return 4
    if k.startswith('ears'):return 5
    if k.startswith('tail'):return 6
    if k.startswith('wings'):return 7
    if k=='skirt':return 3
    if k=='hip_quiver':return 14
    return {'hats':8,'head':9,'horns':9,'accessories':11,'arms':10,'legs':1,'body':10}[folder]

bank=[];manifest=[]
for folder,labels in names.items():
    files=sorted(n for n in z.namelist() if n.startswith(root+folder+'/') and n.endswith('.json'))
    entries=[(file,label,'') for file,label in zip(files,labels.split('|'),strict=True)]
    for file,label,_ in entries.copy():
        if label.startswith('HONGO'):
            path='assets/'+json.loads(z.read(file))['texture'].replace(':','/')
            for suffix in 'abcde':
                alt=path[:-4]+suffix+'.png'
                if alt in z.namelist():entries.append((file,label+suffix.upper(),alt))
    for file,label,variant in entries:
        j=json.loads(z.read(file));key=Path(file).stem
        if j['render_type']=='none' or key.startswith('hair_'):continue
        slot=category(key)
        tex=variant or 'assets/'+j.get('texture','').replace(':','/')
        tex=tex.replace('/textures/armor/knight_armor','/textures/parts/armor/knight_armor')
        image=Image.open(io.BytesIO(z.read(tex))).convert('RGBA') if tex.endswith('.png') and tex in z.namelist() else None
        faces=[];r=j['render_data']
        if j['render_type']=='bedrock':
            for g in r['minecraft:geometry']:
                desc=g['description'];tw=desc['texture_width'];th=desc['texture_height']
                bedrock(g)
        else:
            tw,th=r.get('texture_size',[64,64]);simple(r)
        assert faces,key
        points=np.concatenate([f[0] for f in faces])
        lo=points.min(0);hi=points.max(0);mid=(lo+hi)/2;span=hi-lo
        # Remap attachment planes to Base Blank bind units; retain the internal
        # proportions of each hat, pack and appendage. Keep left/right rigid.
        center={}
        for sign in (-1,1):
            group=[q for q,_,s in faces if s==sign]
            if group:
                arr=np.concatenate(group);center[sign]=(arr.min(0)+arr.max(0))/2
        def fit(q,sign):
            if slot==8:
                scale=min(.72,10.8/max(span[0],span[2]))
                brim=lo[1]
                if key.startswith('witch'):brim=30*.93
                if key.startswith('hat_mushroom'):brim+=1.25
                if key=='hat_maid':return 10,(q-mid)*.72+[0,5.35,-2.65]
                return 10,(q-[mid[0],brim,mid[2]])*scale+[0,5.58,-.54]
            if slot==11:
                scale=min(.78,9.8/span[1])
                return 4,(q-[mid[0],hi[1],lo[2]])*scale+[0,2.7,1.76]
            if slot==14:return 33,(q-mid)*.64+[-3.9,-2,1.4]
            if slot==6:
                rootY=points[points[:,2]<lo[2]+.55,1].mean()
                return 33,(q-[mid[0],rootY,lo[2]])*.86+[0,-2.2,1.8]
            if slot==7:
                coords=(q-[mid[0],mid[1],lo[2]])*.8
                if j['render_type']=='simple':
                    coords[:,0]-=np.sign(coords[:,0])*min(abs(points[:,0]-mid[0]))*.76
                return 4,coords+[0,.1,1.55]
            if slot==5:
                return 10,(q-[mid[0],lo[1],mid[2]])*(6.6/span[0])+[0,4.96,-.4]
            if slot==4:
                return 10,(q-[mid[0],lo[1],mid[2]])*[1,.36,.52]+[0,4.7,-.55]
            if folder=='horns':
                offset=2.0 if key.endswith('left') else -2.0 if key.endswith('right') else 0
                return 10,(q-[mid[0],lo[1],mid[2]])*.69+[offset,5.01,-1.2]
            if key.startswith('snout'):return 10,(q-[mid[0],mid[1],hi[2]])*.75+[0,2.35,-3.15]
            if key.startswith('beard'):return 10,(q-[mid[0],hi[1],mid[2]])*.73+[0,1.89,-3.41]
            if key.startswith('fin'):return 4,(q-[mid[0],mid[1],lo[2]])*.97+[0,-.5,1.7]
            if key.startswith('breasts'):return 4,(q-mid)*(5.6/span[0])+[0,.54,-2.42]
            if slot==3:return 33,(q-[mid[0],hi[1],mid[2]])*[.95,1.8,.68]+[0,-.2,0]
            if key.startswith('claws'):
                return (17 if sign==1 else 23),(q-center[sign])*1.35+[0,-2.8,0]
            if 'armor' in key:
                arm=folder=='arms'
                return ((15 if arm else 36)+(0 if sign==1 else (6 if arm else 3)),
                        (q-center[sign])*(.69 if arm else .82)+[sign*.26,-1.65 if arm else -3,0])
            if key in ('legs_chicken','legs_digitigrade'):
                # Use the same anchor on all pixels in a limb, including its toes.
                return (36 if sign==1 else 39),(q-[sign*1.8,hi[1],0])*[1,17/float(span[1]),1]
            if key=='legs_spider':
                return 33,(q-[0,hi[1],3])*[.86,18.7/span[1],.86]+[0,-1.3,0]
            assert key.startswith('legs_')
            return 33,(q-[mid[0],hi[1],lo[2]])*[.95,17/float(span[1]),.95]+[0,-2.8,-1.4]
        tris=[]
        for quad,col,sign in faces:
            bone,v=fit(quad,sign)
            v=np.rint(v*512).astype(int)
            assert abs(v).max()<32767
            if not np.any(np.cross(v[1]-v[0],v[3]-v[0])):continue
            def emit(vertices):
                tris.append(struct.pack('<B12h3B',bone,*vertices.flatten(),*col))
            if slot==4:
                # The original crests are side-on sprites. Give their pixels
                # depth so they also remain visible from the front in ECC.
                left=v-[150,0,0];right=v+[150,0,0]
                emit(left);emit(right[::-1])
                for i in range(4):
                    e=(i+1)%4
                    emit(np.array([left[i],left[e],right[e],right[i]]))
            else:emit(v)
        assert tris,key
        title=label.encode('ascii')
        flags=int(bool(j.get('hidden_parts')))+2*int(key.startswith('breasts'))
        bank.append(struct.pack('<3B',slot,flags,len(title))+title+struct.pack('<I',len(tris))+b''.join(tris))
        manifest.append(dict(file=file,slot=slot,title=label,author=j.get('author'),texture=tex if image else None))
assert len(bank)==91
out.write_bytes(b'MPM1'+struct.pack('<I',len(bank))+b''.join(bank))
out.with_suffix('.json').write_text(json.dumps(manifest,indent=2)+'\n')
