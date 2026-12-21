"""Convert authorized CustomNPCs assets to native EDW banks (no JVM at runtime)."""
import io,json,struct,sys,zipfile,subprocess,re
from pathlib import Path
from PIL import Image
z=zipfile.ZipFile(sys.argv[1]); out=Path(sys.argv[2]);out.mkdir(parents=True,exist_ok=True)
p='assets/customnpcs/ysm_inventory/'
def js(n):return json.loads(z.read(n))
def img(n):return Image.open(io.BytesIO(z.read(n))).convert('RGBA')
def tex(n):return img('assets/'+n.replace(':','/',1))
def pack(fmt,*x):return struct.pack('<'+fmt,*x)
def name(s):
 b=s.encode('ascii','replace')[:100];return pack('I',len(b))+b
# Native, compact samples from the original user-provided facial atlas.
faces=['face_eyes','face_iris','face_brows','face_mouth','tattoos','marks','decals']
prefix='assets/moreplayermodels/parts/ecc_face/'
facebank=[]
cache={}
for k,cat in enumerate(faces):
 for f in sorted(z.namelist()):
  if not re.fullmatch(re.escape(prefix+cat)+r'_\d+\.json',f):continue
  j=js(f); path=j['texture']; image=cache.setdefault(path,tex(path)) if path not in cache else cache[path]
  layers=[]
  for q in j['render_data']['parts']:
   x,y=q['texture_position']; w,h=q['part_size'][:2]
   if w<=0 or h<=0:continue
   im=image.crop((x,y,x+w,y+h)); size=(max(1,round(w*min(1,30/max(w,h)))),max(1,round(h*min(1,30/max(w,h)))))
   im=im.resize(size,Image.Resampling.LANCZOS)
   # Keep exact relative author placement for eyes/iris/brows/mouth. Body marks are centered on torso.
   tx,ty=q['translate'][:2]; sx,sy=q['scale'][:2]
   layers.append(pack('4fII',tx,ty,w*sx,h*sy,*size)+im.tobytes())
  if layers:facebank.append(pack('I',k)+name(j['name'])+pack('I',len(layers))+b''.join(layers))
(out/'faces.edb').write_bytes(b'EDF1'+pack('I',len(facebank))+b''.join(facebank))
# CC0 assets only; no conversion or redistribution of third-party restricted models.
catalog=js(p+'catalog.json'); credits=js(p+'ATTRIBUTION.json'); allowed={a['source'] for a in credits if a.get('metadata',{}).get('license',{}).get('type')=='CC 0'}
slots=['tops','pants','shoes','skirts','hair','ears','tails','wings','hats','accessories_head','accessories_body']
parts=[]
for item in catalog['parts']:
 if item['model'] not in allowed or item['slot'] not in slots:continue
 d=z.read(p+f"part{item['id']}.bin");magic,g=struct.unpack_from('>II',d);assert magic==0x45434342
 if not g:continue
 im=tex(item['texture']); off=8; tris=[]
 for _ in range(g):
  bone,n=struct.unpack_from('>II',d,off);off+=8
  for i in range(n):
   a=struct.unpack_from('>15f',d,off);off+=60
   if bone>=42:continue
   u=sum(a[j] for j in (3,8,13))/3;v=sum(a[j] for j in (4,9,14))/3
   r,g,b,alpha=im.getpixel((min(im.width-1,max(0,int(u*im.width))),min(im.height-1,max(0,int(v*im.height)))))
   if alpha<80:continue
   tris.append(pack('I9f4B',bone,*[a[j] for j in (0,1,2,5,6,7,10,11,12)],r,g,b,alpha))
 assert off==len(d)
 if tris:parts.append(pack('I',slots.index(item['slot']))+name(item['name'])+pack('I',len(tris))+b''.join(tris))
(out/'parts.edb').write_bytes(b'EDP1'+pack('I',len(parts))+b''.join(parts))
# Numeric keyframe clips from CC0 model sources, using matching rig bone names.
bones=re.findall(r'\{"([^"]+)",-?\d+,\{',Path('src/BaseBlankData.h').read_text().split('inline constexpr Cube')[0])
anims=[]
def vec(v):
 if isinstance(v,(int,float)):return [v]*3
 if isinstance(v,list) and len(v)==3 and all(isinstance(a,(int,float)) for a in v):return v
 return None
for item in catalog['animations']:
 if item['model'] not in allowed:continue
 j=js(p+f"anim{item['id']}.json")['animation'];length=j.get('animation_length',1)
 if not isinstance(length,(int,float)) or length<=0:continue
 tracks=[]
 for bn, channels in j.get('bones',{}).items():
  if bn not in bones:continue
  for ch,v in channels.items():
   if ch not in ('rotation','position','scale'):continue
   vv=vec(v);keys=[(0,vv)] if vv else []
   if isinstance(v,dict):
    for t,k in v.items():
     try:t=float(t)
     except ValueError:continue
     if isinstance(k,dict):k=k.get('post',k.get('pre'))
     kv=vec(k)
     if kv:keys.append((t,kv))
   if keys:
    keys.sort();tracks.append(pack('III',bones.index(bn),('rotation','position','scale').index(ch),len(keys))+b''.join(pack('4f',t,*v) for t,v in keys))
 if tracks:anims.append(name(item['name']+' '+item['state'])+pack('fI',length,len(tracks))+b''.join(tracks))
(out/'motions.edb').write_bytes(b'EDA1'+pack('I',len(anims))+b''.join(anims))
# Voice profiles from the user-supplied sound library, converted to PCM for WinMM.
voices=[]
for sex in ('male','female','girl'):
 for style in ('villager','heroic','evil'):
  base='assets/customnpcs/sounds/human/'+sex+'/'+style+'/'
  sounds=[base+'attack1.ogg',base+'attack2.ogg']
  preview=next((f for f in z.namelist() if f.startswith(base) and f.endswith('.ogg') and not any(x in f.rsplit('/',1)[-1] for x in ('attack','hurt','death'))),sounds[0])
  sounds.append(preview);bank=[]
  for f in sounds:
   wav=subprocess.run(['ffmpeg','-v','error','-i','pipe:0','-ac','1','-ar','16000','-f','wav','pipe:1'],input=z.read(f),capture_output=True,check=True).stdout
   # ffmpeg writes unknown size for pipes; fix RIFF and data size.
   wav=bytearray(wav);struct.pack_into('<I',wav,4,len(wav)-8); di=wav.index(b'data',12);struct.pack_into('<I',wav,di+4,len(wav)-di-8)
   bank.append(pack('I',len(wav))+wav)
  voices.append(name(sex+' '+style)+b''.join(bank))
(out/'voices.edb').write_bytes(b'EDV1'+pack('I',len(voices))+b''.join(voices))
(out/'credits.json').write_text(json.dumps([x for x in credits if x['source'] in allowed],ensure_ascii=False,indent=2))
print('faces',len(facebank),'parts',len(parts),'motions',len(anims),'voice profiles',len(voices))
