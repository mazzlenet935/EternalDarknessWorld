"""Build EDW's append-only V68 extension. Run from repo root with the original JAR."""
import io, json, math, re, struct, sys, zipfile
from pathlib import Path
from collections import Counter

jar=zipfile.ZipFile(sys.argv[1])
# Optional private add-on: pass a game directory as the second argument.
# Its data and attribution stay in the installation, outside the Git build.
local=Path(sys.argv[2])/'assets/identity' if len(sys.argv)>2 else None
pending=[]
out=Path('assets/identity')
if not local: out.mkdir(exist_ok=True,parents=True)
bones=re.findall(r'\{"([^"]+)",-?\d+,\{',Path('src/BaseBlankData.h').read_text().split('inline constexpr Cube')[0])
def js(path):
    return json.loads(jar.read(path))
def pack(fmt,*values):
    return struct.pack('<'+fmt,*values)
def number(x):
    return isinstance(x,(float,int)) and math.isfinite(x)
seen=set()
clips=[]
audit=Counter()
def register(label,length,tracks,existing=False):
    source=label.split()[0]
    encoded=[]
    for (bone,ch),keys in sorted(tracks.items()):
        if not keys: continue
        keys=sorted(dict(keys).items())
        rest=(1.,)*3 if ch==2 else (0.,)*3
        if all(tuple(v)==rest for _,v in keys): continue
        if all(v==keys[0][1] for _,v in keys): keys=[(0,keys[0][1])]
        assert all(t>=0 and all(map(number,v)) for t,v in keys)
        encoded.append(pack('III',bone,ch,len(keys))+b''.join(pack('4f',t,*v) for t,v in keys))
    if not encoded or not number(length) or length<=0:
        audit[source+' incompatible']+=1
        return
    signature=pack('fI',length,len(encoded))+b''.join(encoded)
    if signature in seen:
        audit[source+' duplicate']+=1
        return
    seen.add(signature)
    if existing: return
    name=label.encode('ascii','replace')[:100]
    clips.append(pack('I',len(name))+name+signature)
    audit[source+' added']+=1

def bedrock(label,anim,existing=False,mpm=False):
    tracks={}
    length=anim.get('animation_length',1)
    if not number(length): return
    for bone,channels in anim.get('bones',{}).items():
        if mpm: bone={'left_leg':'LeftLeg','right_leg':'RightLeg'}.get(bone)
        if bone not in bones or bone.endswith('Locator'): continue
        for ch,key in enumerate(('rotation','position','scale')):
            if key not in channels: continue
            # Keep translations on the trunk. Never move a joint out of its socket.
            if ch==1 and bone not in ('Root','MAllBody','AllBody','UpBody','DownBody'): continue
            raw=channels[key]
            if mpm:
                if not raw: continue
                if anim.get('loop'): raw=raw+[raw[0]]
                raw={i*length/max(1,len(raw)-1):v for i,v in enumerate(raw)}
            keys=[]
            for time,val in (raw.items() if isinstance(raw,dict) else [(0,raw)]):
                try: t=float(time)
                except ValueError: continue
                if isinstance(val,dict): val=val.get('post',val.get('pre'))
                if number(val): val=[val]*3
                if not isinstance(val,list) or len(val)!=3 or not all(map(number,val)): continue
                if ch==2 and not all(.5<=x<=1.5 for x in val): continue
                if ch==1 and max(map(abs,val))>32: continue
                if t>=0: keys.append((t,val))
            if keys: tracks[bones.index(bone),ch]=keys
    if 'animation_length' not in anim and tracks:
        length=max(1,max(t for k in tracks.values() for t,_ in k))
    register(label,length,tracks,existing)

# Match the existing import_identity.py bank and its attribution policy.
p='assets/customnpcs/ysm_inventory/'
credits=js(p+'ATTRIBUTION.json')
allowed={a['source'] for a in credits if a.get('metadata',{}).get('license',{}).get('type')=='CC 0'}
old=set()
for item in js(p+'catalog.json')['animations']:
    if item['model'] in allowed:
        old.add(item['id'])
        bedrock('Legacy '+item['state'],js(p+'anim%d.json'%item['id'])['animation'],True)
for path in sorted(jar.namelist()):
    if path.endswith('.animation.json') and '/animations/' in path:
        group=path.split('/')[-3]
        tag='Studio2' if '/studio2/' in path else 'YSM' if 'yes_steve_model' in path else group
        for key,anim in js(path)['animations'].items():
            bedrock(tag+' '+key,anim)
    elif path.startswith('assets/moreplayermodels/animations/') and path.endswith('.json'):
        for key,anim in js(path).items():
            bedrock('MPM '+key,anim,mpm=True)
    elif re.fullmatch(p+r'anim\d+.json',path):
        data=js(path)
        if int(Path(path).stem[4:]) in old: continue
        source=data['source']
        if not isinstance(source,int) or not 0<=source<len(credits): continue
        if credits[source]['source'] not in allowed:
            pending.append((source,data))
            audit['YSM outside existing source policy']+=1
            continue
        bedrock('YSM '+credits[source]['source']+' '+data['state'],data['animation'])

# EternalAnimationLibrary.load: big-endian EAN2. Track.mask bits 1 rotation,
# 2 position. The runtime uses radians and Y-down ModelPart coordinates.
stream=io.BytesIO(jar.read('assets/customnpcs/eternal_animations/animations.eanim'))
def read(fmt):
    fmt='>'+fmt
    return struct.unpack(fmt,stream.read(struct.calcsize(fmt)))
magic,count=read('4sI')
assert magic==b'EAN2'
mapping=['AllBody','UpBody','Head','RightArm','LeftArm','RightLeg','LeftLeg']
for _ in range(count):
    name=stream.read(read('H')[0]).decode()
    duration,n=read('fB')
    tracks={}
    for j in range(n):
        part,mask,size=read('BBH')
        keys=[read('7f') for _ in range(size)]
        bone=bones.index(mapping[part])
        if mask&1:
            values=[]
            for t,x,y,z,*_ in keys:
                # Root rotates in world space. Anatomical legs use the same
                # hard limits as applySafeEpicLeg; retain unwrapped spins elsewhere.
                v=[math.degrees(a) for a in (x,-y,z)]
                if part in (5,6) and not name.startswith('parcool'):
                    v=[min(limit,max(-limit,math.remainder(a,360))) for a,limit in zip(v,(150,70,70))]
                values.append((t,v))
            tracks[bone,0]=values
        if mask&2 and part==0:
            # Root units are metres, unlike the local limb offsets in pixels.
            tracks[bone,1]=[(t,[x*16,y*16,z*16]) for t,_,_,_,x,y,z in keys if max(abs(x),abs(y),abs(z))<=2]
    register(name.replace(':',' ',1),duration,tracks)
assert stream.read()==b''
def write_bank(file):
    file.write_bytes(b'EDA1'+pack('I',len(clips))+b''.join(clips))

print(len(clips),dict(audit))
if not local:
    write_bank(out/'extended.edb')
else:
    if not (local/'extended.edb').is_file():
        raise SystemExit('Expected an existing EDW 0.0.37 game installation')
    clips.clear()
    for source,data in pending:
        bedrock('YSM '+credits[source]['source']+' '+data['state'],data['animation'])
    (local/'ysm-local-credits.json').write_text(json.dumps(credits,ensure_ascii=False,indent=2),encoding='utf8')
    write_bank(local/'ysm-local.edb')
    print('Local YSM additions:',len(clips))
