"""Assemble the offline browser demo. Python 3.9+, standard library only."""
from pathlib import Path
import base64, json, sys

root=Path(__file__).resolve().parent
target=root.parent/'docs/index.html'
assets=root/'assets'
cities=json.loads((assets/'cities.json').read_text(encoding='utf-8'))
pics=[]
for name in ['weather','clock','battery']:
    data=(assets/(name+'.png')).read_bytes()
    pics.append('data:image/png;base64,'+base64.b64encode(data).decode('ascii'))
js='const cities='+json.dumps(cities,ensure_ascii=False)+',pics='+json.dumps(pics)+';\n'
js+='\n'.join((root/f).read_text(encoding='utf-8') for f in ['art.js','app.js','draw.js'])
html=(root/'layout.html').read_text(encoding='utf-8')
mobile=html.split('@media(max-width:780px){')[1].split('@media(max-width:360px)')[0].strip()[:-1]
html=html.replace('@media(min-width:781px){', '</style><style id="phoneStyle" media="not all">'+mobile+'</style><style>@media(min-width:781px){')
data=html.replace('/*APP*/',js).encode('utf-8')
if '--check' in sys.argv:
    if target.read_bytes()!=data:raise SystemExit("Preview is stale. Run python3 WebConsole/build.py")
    print("Preview matches sources.")
else:
    target.parent.mkdir(exist_ok=True)
    target.write_bytes(data)
    print("Wrote",target)
