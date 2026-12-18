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


print(combine(base,path,out))
