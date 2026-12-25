from pathlib import Path
import re,subprocess
root=Path('src/core')
ui={}
def add(msg,pt,track=0,weight=0,cap=222,halo=0):
    key=(msg,pt,round(track*100))
    ui[key]=f'{pt} {track} {weight} {cap} {halo} {msg}\n'
def title(msg):add(msg,16,2,1,157,1)
for m in re.findall(r'{SP_\w+,"([^"]+)"',(root/'abyss.cpp').read_text())+['星尘鲸','天气','电池供电','外接电源','充电中']:title(m)
net=Path('src/board/net.cpp').read_text()
for city in re.findall(r'{"([^"]+)"',net.split('const City CITIES[]')[1].split('};')[0]):
    for wx in sorted(set(re.findall('return "([^"]+)"',net.split('const char *wx_text(int code)')[1].split('}')[0]))|{'少云'}):
        title(city+'  ·  '+wx)
add('过境访客',15,3)
add('饱食度',14,1)
for i in range(1,6):add(f'鱼数 {i}/5',13,.25)
for i in range(101):
    add(f'{i}%',27,0,0,86,1)
    add(f'{i}%',34,0,0,94,1)
    add(f'平均饱食度 {i}%',13,.25,0,120)
    add(f'湿度 {i}%',13,0,0,72)
    add(f'音量 {i}',14,.45)
for i in range(-85,86):
    add(f'{i}°',43,.2,-1,166,1)
    add(f'体感 {i}°',13,0,0,68)
for i in range(201):
    add(f'{i} km/h',13,0,0,55)
    add(f'{i} 分钟前更新',12,.65)
for i in range(60):add(f'{i:02}',48,-1,-1,69,1)
for i in range(250,451):add(f'{i/100:.2f} V',14,.3,0,57)
for i in range(-127,1):add(f'{i} dBm',14,.15,0,66)
for m in ['配网模式','未联网']:add(m,14,.15,0,66)
for m in ['正在获取天气','未联网']:add(m,19)
for m in ['密码 12345678','等待天气更新','等待网络对时','打开 192.168.4.1']:add(m,14)
add('无电池',14,.3)
add('-- : --',38)
add('USB',34,0,0,94,1)
for m in ['CyberTank-',*'0123456789ABCDEF']:add(m,15)
for i in range(100):add(f'20{i:02}.',14,.8,0,222,1)
for i in range(1,13):
    for j in range(1,32):add(f'{i:02}.{j:02}',14,.8,0,222,1)
for m in '日一二三四五六':add('周'+m,14,.8,0,222,1)
data=subprocess.check_output(['build-ui/bake'],input=''.join(ui.values()).encode())
tiles={bytes(16):0}
ids=[]
items=[]
pos=0
for (msg,pt,track),spec in ui.items():
    hsh=2166136261
    for b in msg.encode():hsh=((hsh^b)*16777619)&0xffffffff
    w,h=data[pos:pos+2];pos+=2
    glow=int(spec.split()[4])
    items.append((hsh,pt,track,len(ids),w,h,glow,msg))
    for layer in range(1+glow):
        buf=data[pos:pos+w*h];pos+=w*h
        for j in range(0,h,4):
            for i in range(0,w,4):
                tile=b''.join(buf[k*w+i:k*w+min(i+4,w)].ljust(4,b'\0') for k in range(j,j+4))
                ids.append(tiles.setdefault(tile,len(tiles)))
assert pos==len(data) and len(tiles)<65536
print(len(items),len(tiles),len(ids),len(tiles)*16+len(ids)*2)
with (root/'ui_tiles.inc').open('w') as f:
    print('// Generated 4x4 coverage tiles for the 240px interface. Tile 0 is empty.\nstatic const uint8_t coverage[][16]={',file=f)
    for tile in tiles:print('{'+','.join(map(str,tile))+'},',file=f)
    print('};\nstatic const uint16_t indices[]={',file=f)
    for i in range(0,len(ids),32):print(','.join(map(str,ids[i:i+32]))+',',file=f)
    print('};\nstatic const Label labels[]={',file=f)
    for key,pt,track,start,w,h,g,m in sorted(items):print(f'{{{key}u,{start},{track},{pt},{w},{h},{g},"{m}"}},',file=f)
    print('};',file=f)
