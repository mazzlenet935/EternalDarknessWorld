"""Build the optional private, neutral YSM bank from V68. Requires Pillow."""
import io, json, struct, sys, zipfile
from pathlib import Path
from PIL import Image

jar=zipfile.ZipFile(sys.argv[1])
out=Path(sys.argv[2])
out.mkdir(exist_ok=True,parents=True)
prefix='assets/customnpcs/ysm_inventory/'
items=[a for a in json.loads(jar.read(prefix+'catalog.json'))['parts'] if a['slot']=='hair']
assert [i['id'] for i in items]==[2,13,26,32,39,47,54,61,69,78,86,91,100,108,114,124,128,138,145,151,162,171,178,186]
bank=bytearray(b'YHW1'+struct.pack('<I',len(items)))
for index,item in enumerate(items):
    name='YSM '+(item['name'] if index<2 else item['name'][3:].replace('_',' ')).upper()
    buf=jar.read(prefix+'part%d.bin'%item['id'])
    magic,groups=struct.unpack_from('>II',buf)
    assert magic==0x45434342
    tex=Image.open(io.BytesIO(jar.read('assets/'+item['texture'].replace(':','/')))).convert('RGBA')
    offset=8
    triangles=[]
    for _ in range(groups):
        bone,count=struct.unpack_from('>II',buf,offset)
        offset+=8
        assert bone==10
        for j in range(count):
            row=struct.unpack_from('>15f',buf,offset)
            offset+=60
            uv=[sum(row[k::5])/3 for k in (3,4)]
            r,g,b,alpha=tex.getpixel(tuple(max(0,min(n-1,int(q*n))) for n,q in zip(tex.size,uv)))
            if alpha<80:continue
            triangles.append(([row[k] for k in (0,1,2,5,6,7,10,11,12)],.3*r+.6*g+.1*b))
    assert offset==len(buf) and 0<len(triangles)<=16000
    peak=max(1,max(v for _,v in triangles))
    bank+=struct.pack('<I',len(name))+name.encode('ascii')+struct.pack('<I',len(triangles))
    for points,light in triangles:
        bank+=struct.pack('<9fB',*points,round(166+89*light/peak))
(out/'ysm-hair.edb').write_bytes(bank)
(out/'ysm-hair-credits.json').write_bytes(jar.read(prefix+'ATTRIBUTION.json'))
