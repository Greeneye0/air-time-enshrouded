from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import json, sys
from universal import combine
root=Path(__file__).resolve().parent
out=root/'dist'
out.mkdir(exist_ok=True)
native=root/'bin/loader'
managed=root/'build/kiln-controls'
version=json.loads((root/'mod.json').read_text())['version']
files={'README.txt':root/'README.md','LICENSE':root/'LICENSE'}
for edition,folder,prefix,names in [
    ('-Standalone',native,'greeneye/air-time/',('air-time.dll','mod.json')),
    ('',managed,'kiln/mods/air-time-controls/',('AirTimeControls.dll','kiln.mod.json'))]:
    for name in names:
        files[prefix+name]=folder/name
    if folder==managed:
        for image in sorted((managed/'previews').glob('*.png')):files[prefix+'previews/'+image.name]=image
    files[prefix+'mod-icon.png']=root/'kiln/mod-icon.png'
    if folder==native:files[prefix+'launcher-icon.png']=root/'greeneye-icon.png'
    path=root/'build'/('Standalone' if edition else 'Kiln')/f'Air-Time-{version}.zip'
    path.parent.mkdir(parents=True,exist_ok=True)
    with ZipFile(path,'w',ZIP_DEFLATED) as z:
        if edition:
            base=path
            loader=Path(sys.argv[1]) if len(sys.argv)>1 else root.parent/'_release/pair-1216/Released/Radiance-1.2.3.zip'
            with ZipFile(loader) as source:
                for item in ['dbgcore.dll','LINUX.txt','dinput8-chain.ini.example']:
                    z.writestr(item,source.read(item))
        for name,source in files.items():z.write(source,name)
    with ZipFile(path) as z:
        assert z.testzip() is None
        for name,source in files.items():
            assert z.read(name)==source.read_bytes()
            if name.endswith('.json'):assert json.loads(z.read(name).decode('utf-8-sig'))['version']==version
    print(path)


client=combine(base,path,out)
print(client)
server=out/f'Air-Time-Server-{version}.zip'
prefix='greeneye/air-time/'
with ZipFile(client) as source:
    manifest=json.loads(source.read(prefix+'mod.json'))
    assert manifest['side']=='client' and manifest['kilnSharedFunctions']=='engine'
    manifest.update(side='server',description='Experimental dedicated server flight rules for Air Time. Match client and server settings.')
    dll=root/'build/dedicated/air-time.dll'
    if dll.read_bytes()==source.read(prefix+'air-time.dll'):
        raise ValueError('Server build is identical to the client')
    with ZipFile(server,'w',ZIP_DEFLATED) as z:
        z.writestr('dbgcore.dll',source.read('dbgcore.dll'))
        z.writestr(prefix+'mod.json',json.dumps(manifest,indent=2))
        z.write(dll,prefix+'air-time.dll')
        z.write(root/'SERVER.md','README.txt')
        z.write(root/'LICENSE','LICENSE')
with ZipFile(server) as z:
    assert z.testzip() is None and json.loads(z.read(prefix+'mod.json'))==manifest
    assert z.read(prefix+'air-time.dll')==dll.read_bytes()
print(server)
