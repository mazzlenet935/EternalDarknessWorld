"""Convert V68 tails. Arguments: JAR, public identity dir, private identity dir.
Requires numpy and Pillow. Only the first output may be distributed under CC BY-NC-SA.
"""
import io, json, struct, sys, zipfile
from pathlib import Path
import numpy as np
from PIL import Image

jar = zipfile.ZipFile(sys.argv[1])
prefix = 'assets/customnpcs/ysm_inventory/'
items = {x['id']: x for x in json.loads(jar.read(prefix+'catalog.json'))['parts'] if x['slot']=='tails'}
credits = {x['source']: x for x in json.loads(jar.read(prefix+'ATTRIBUTION.json'))}

def mesh(item):
    data = jar.read(prefix+'part%d.bin'%item['id'])
    offset = 8
    groups = []
    for i in range(struct.unpack_from('>II', data)[1]):
        bone, count = struct.unpack_from('>II', data, offset)
        if bone != 33:
            raise ValueError('Expected pelvis')
        offset += 8
        groups.append(np.frombuffer(data, '>f', count*15, offset).reshape(-1,3,5))
        offset += 60*count
    if offset != len(data):
        raise ValueError('Unexpected mesh data')
    first = np.unique(groups[0].reshape(-1,5)[:,:3], axis=0)
    distance = -first[:,1] if item['id']==133 else first[:,2]
    root = first[distance.argsort()[:4]].mean(0)
    triangles = np.concatenate(groups)
    if len(triangles)<500:
        a,b,c = triangles.transpose(1,0,2)
        d,e,f = (a+b)/2,(b+c)/2,(c+a)/2
        triangles = np.concatenate([np.stack(t,1) for t in [(a,d,f),(b,e,d),(c,f,e),(d,e,f)]])
    tex = np.asarray(Image.open(io.BytesIO(jar.read('assets/'+item['texture'].replace(':','/')))).convert('RGBA'))
    h,w = tex.shape[:2]
    weights = np.array([[1/3]*3,[.6,.2,.2],[.2,.6,.2],[.2,.2,.6]])
    u,v = ((weights @ triangles[:,:,3:])*[w,h]).astype(int).transpose(2,0,1)
    samples = tex[v.clip(0,h-1),u.clip(0,w-1)].astype(float)
    alpha = samples[:,:,3]
    rgb = (samples[:,:,:3]*alpha[:,:,None]).sum(1)/alpha.sum(1).clip(1)[:,None]
    xyz = ((triangles[:,:,:3]-root)*.6+[0,-.158,.085])*8192
    return b''.join(struct.pack('<9h3B',*np.rint(pt.ravel()).astype(int),*np.rint(color).astype(int))
                    for pt,color,opacity in zip(xyz,rgb,alpha.mean(1)) if opacity>=80)

def build(folder, ids, private=False):
    folder = Path(folder)
    folder.mkdir(exist_ok=True, parents=True)
    stem = 'ysm-tails-local' if private else 'ysm-tails'
    bank = bytearray(struct.pack('<4sI',b'YTL1',len(ids)))
    sources = []
    for key in ids:
        item = items[key]
        source = credits[item['model']]
        if not private and source['metadata']['license']['type']!='CC BY-NC-SA 4.0':
            raise ValueError('Not licensed for this bank')
        sources.append(source)
        name = ('YSM '+item['name'][3:].upper().replace('_',' ')).encode('ascii')
        body = mesh(item)
        if not body:
            raise ValueError(name)
        bank += struct.pack('<I',len(name))+name+struct.pack('<I',len(body)//21)+body
    (folder/(stem+'.edb')).write_bytes(bank)
    info = dict(license='Private only' if private else 'https://creativecommons.org/licenses/by-nc-sa/4.0/',
                changes='CustomNPCs V68 YSM tails adapted for EDW: pelvis fit, subdivision, baked diffuse colors, quantization.',
                sources=sources)
    (folder/(stem+'-credits.json')).write_text(json.dumps(info,ensure_ascii=False,indent=2),encoding='utf8')

# Order is part of the saved character format.
build(sys.argv[2],[24,31,45,52,64,72,80,102,106,113,122,133,137,150,160,173,174,184])
build(sys.argv[3],[95,148],True)
