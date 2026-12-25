"""Reconstruct a verified PlatformIO project from a pinned base and local changes."""
from pathlib import Path
from tempfile import TemporaryDirectory
import argparse, hashlib, json, os, subprocess
ROOT=Path(__file__).resolve().parent.parent
BASE='402ffb4a74142c388a68a0ac49b05eaf06366f3a'
URL='https://github.com/Ithelian/CyberAquarium.git'

def sha(data):
    return hashlib.sha256(data).hexdigest()

def read_git(repo, name):
    return subprocess.check_output(['git','-C',str(repo),'show',BASE+':'+name])

def normalize(name,data):
    if name!='src/core/font_gen.c':
        return data
    # Reflow the same byte array before adding the extra character masks.
    tag=b'static const uint8_t FONT_UI_L_bits[] = {'
    a=data.index(tag)+len(tag)
    b=data.index(b'};',a)
    vals=[v.strip() for v in data[a:b].split(b',') if v.strip()]
    return data[:a]+b'\n'.join(b','.join(vals[i:i+20])+b',' for i in range(0,len(vals),20))+data[b:]

def splice(data,changes):
    source=data.decode('utf-8').splitlines(True)
    lines=[]
    pos=0
    for edit in changes:
        start=edit['start']
        if not (pos<=start<=start+edit['remove']<=len(source)):
            raise ValueError('Invalid line range')
        lines.extend(source[pos:start])
        lines.extend(edit['insert'])
        pos=start+edit['remove']
    return ''.join(lines+source[pos:]).encode('utf-8')

def safe(root,name):
    path=(root/name).resolve()
    if root.resolve() not in path.parents:raise ValueError('Path outside project')
    return path

def assemble(repo,out,check):
    files=json.loads((ROOT/'tools/manifest.json').read_text(encoding='utf-8'))
    ready={}
    for name,desc in files.items():
        if 'base' in desc:
            original=desc['base']
            data=read_git(repo,original) if (repo/'.git').exists() else safe(repo,original).read_bytes()
            data=data.replace(b'\r\n',b'\n')
            if sha(data)!=desc['input']:raise ValueError('Wrong upstream revision: '+original)
            if 'edits' in desc:
                edits=json.loads(safe(ROOT,desc['edits']).read_text(encoding='utf-8'))
                data=splice(normalize(original,data),edits)
        else:
            data=safe(ROOT/'overlay',name).read_bytes()
        if sha(data)!=desc['output']:raise ValueError('Source hash mismatch: '+name)
        ready[name]=data
    for name,data in ready.items():
        target=safe(out,name)
        if check and not target.exists():raise ValueError('Missing: '+name)
        if target.exists() and target.read_bytes()!=data:
            raise ValueError('Existing file has local edits. Use --out with a new directory: '+name)
    if not check:
        for name,data in ready.items():
            target=safe(out,name)
            target.parent.mkdir(parents=True,exist_ok=True)
            if not target.exists():target.write_bytes(data)
            if target.suffix=='.sh':target.chmod(0o755)
    print('Verified',len(ready),'files in',out)

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--upstream',type=Path,help='Local upstream Git checkout or pristine exported source tree')
    parser.add_argument('--out',type=Path,default=ROOT/'Firmware')
    parser.add_argument('--check',action='store_true',help='Only compare existing files')
    args=parser.parse_args()
    if args.upstream:
        assemble(args.upstream.resolve(),args.out.resolve(),args.check)
        return
    with TemporaryDirectory(prefix='abyss-base-') as tmp:
        repo=Path(tmp)
        subprocess.run(['git','init','-q',str(repo)],check=True)
        subprocess.run(['git','-C',str(repo),'fetch','--no-tags','--depth=1',URL,BASE],check=True)
        assemble(repo,args.out.resolve(),args.check)
if __name__=='__main__':
    main()
