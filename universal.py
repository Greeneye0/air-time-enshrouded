"""Build the single public download from the two independently built variants."""
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED
import json, sys, shutil, re

def reference(data, version, town):
    text = data.decode("utf-8-sig").replace("\r", "")
    text = text.replace("greeneye\\linux\\", "").replace("greeneye/linux/", "")
    text = text.replace("Copy everything from this zip", "Copy dbgcore.dll and the greeneye folder")
    text = text.replace("import the Kiln bundle", "import this ZIP")
    text = text.replace("The normal Greeneye download", "The standalone installation")
    if town:
        text = re.sub(r"^Town Portals [\d.]+", "Town Portals "+version, text)
        start = text.index("\nINSTALL\n")
        end = text.index("\nLinux (", start)
        text = text[:start]+"\nINSTALL\nFollow README.txt. Each player and the dedicated server need Town Portals.\n"+text[end:]
        text = text.replace(" (in both the client and server folders)", "")
    return text.encode()

def combine(base, kiln, destination):
    destination.mkdir(parents=True, exist_ok=True)
    target = destination / base.name
    if target.resolve() in (base.resolve(), kiln.resolve()):
        raise ValueError("Use a separate output directory")
    tmp = target.with_suffix('.tmp')
    with ZipFile(base) as a, ZipFile(kiln) as b, ZipFile(tmp,'w',ZIP_DEFLATED,compresslevel=2) as out:
        control, = [json.loads(b.read(n).decode('utf-8-sig')) for n in b.namelist() if n.endswith('/kiln.mod.json')]
        cid = control['id']
        version = control['version']
        if not base.name.endswith('-'+version+'.zip'):
            raise ValueError('Mismatched versions')
        files = {}
        def add(z,n,path):
            if path in files:
                old,key = files[path]
                if old.read(key)!=z.read(n):
                    raise ValueError('Inconsistent payload '+path)
            files[path]=z,n
        if cid=='worst-map-hd':
            if 'settingsFor' in control:
                raise ValueError('HD Map is an independent add-on')
            guide="""Install The Worst Map Mod 1.3.73 or newer first.
Kiln: Keep both base map entries enabled. Use Add Mod to import this ZIP intact
into the same profile. This add-on has just one entry, HD Map and Minimap.
If switching from standalone, leave greeneye/unlock-map-markers in place and move
The Worst Map Mod to Kiln first. For updates, use Add Mod in the same profile.
If switching from a previous HD download, check the new terrain in game before
removing the old HD add-on. Keep the base mod and its settings.
Standalone: Copy hdworld.pak and hdzones.bin from kiln/mods/worst-map-hd/
into greeneye/unlock-map-markers/ beside the base mod DLL. No Kiln installation is needed.
In game, open the Map Key settings and turn on HD Map under World Map.
For standalone removal, delete only hdworld.pak and hdzones.bin from that folder.
"""
            for file in ['hdworld.pak','hdzones.bin']:
                if a.getinfo('greeneye/unlock-map-markers/'+file).CRC!=b.getinfo('kiln/mods/worst-map-hd/'+file).CRC:
                    raise ValueError(file)
        else:
            manifest, = [n for n in b.namelist() if n.endswith('/mod.json')]
            mod = json.loads(b.read(manifest))
            if mod['version']!=version: raise ValueError('Native version mismatch')
            mid = mod['id']
            if control.get('settingsFor') != {'engine':'greeneye','id':mid} or not 1 <= len(control['name'].strip()) <= 30 or control['name'].endswith(' Settings'):
                raise ValueError(f'Incorrect settings companion for {mid}')
            guide=f"""Choose one installation method. This ZIP includes the mod and its Kiln settings.

KILN
1. Close the game. In Kiln, select your profile and choose Add Mod.
2. Select this ZIP without extracting it.
3. Keep the Greeneye entry enabled. It runs the mod.
   Enable the Kiln companion for "{control['name']}" to use in-game Kiln controls.
   For the original controls, turn off only that settings entry.
4. Launch through Kiln. {'Open the main menu' if mid=='continue' else 'Enter a world'} and check Settings in the Kiln menu.

Kiln includes the Greeneye runtime by default. If you disabled it, include
Greeneye when installing the Kiln runtime. Kiln ignores the bundled dbgcore.dll.
To skip the mod next launch, disable both entries in your profile.

SWITCHING FROM STANDALONE TO KILN
1. Close Enshrouded. Leave the greeneye folder in place so the mod can
   keep using your settings and player data.
2. On Windows, if you're moving all your Greeneye mods to Kiln, move the
   standalone Greeneye loader (dbgcore.dll) out of the game folder.
   If another mod needs it, check its instructions before switching.
3. Follow the Kiln steps above.

ALREADY USING KILN?
Import the updated ZIP into the same profile with Add Mod. Keep Greeneye enabled.

Standalone: Close the game. Copy dbgcore.dll and the greeneye folder beside enshrouded.exe.
Linux and Steam Deck users should follow LINUX.txt for the loader.
See Standalone-reference.txt for gameplay and configuration details.
"""
            if mid == 'air-time':
                guide += f"\nDedicated server admins also need Air-Time-Server-{version}.zip on the server. Match flight settings manually. See Standalone-reference.txt for setup.\n"
            if mid == 'hollow-halls-progression':
                guide += "To customize settings, copy hollow-halls-progression.ini.example to hollow-halls-progression.ini only if you have no existing INI.\n"
            if mod['side']=='both' and mid!='town-portal':
                guide += "Dedicated server: Copy dbgcore.dll and greeneye beside enshrouded_server.exe.\n"
            town = 'client/dbgcore.dll' in a.namelist()
            if town:
                guide+="""
Dedicated server: Copy dbgcore.dll and the two files mod.json and
town-portal.dll from greeneye/town-portal/ into the matching folders beside
enshrouded_server.exe. The server needs no Kiln controls or client artwork.
"""
            for n in a.namelist():
                if n.endswith('/'): continue
                path=n.split('/',1)[1] if town and n.startswith(('client/','server/')) else n
                if path.startswith('greeneye/linux/'): path=path[len('greeneye/linux/'):]
                if path.endswith('.ini'): path+='.example'
                if path in ('README.txt','INSTALL.txt'):
                    out.writestr('Standalone-reference.txt',reference(a.read(n),version,town))
                    continue
                add(a,n,path)
            if 'dbgcore.dll' not in files or manifest not in files: raise ValueError(mid)
        for n in b.namelist():
            if n.endswith('/') or n=='README.txt':continue
            add(b,n,n+'.example' if n.endswith('.ini') else n)
        out.writestr('README.txt',base.stem+'\n\n'+guide)
        for path,(src,key) in files.items():
            with src.open(key) as r,out.open(path,'w') as w:shutil.copyfileobj(r,w,1024*1024)
    with ZipFile(tmp) as z:
        if z.testzip():raise ValueError('Invalid archive')
    if cid=='worst-map-controls':
        import subprocess
        subprocess.run([sys.executable,Path(__file__).resolve().parents[1]/'patchcheck/map_data.py',
                        '--chests-only','--artifact',tmp],check=True)
    tmp.replace(target)
    return target

