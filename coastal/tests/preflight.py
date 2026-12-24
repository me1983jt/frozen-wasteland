"""Run portable pre-APK checks; does not claim Android runtime verification."""
import pathlib, subprocess, tempfile, sys
root=pathlib.Path(__file__).resolve().parents[1]
def run(args):
    print('+', *map(str,args),flush=True)
    subprocess.run(args,cwd=root,check=True)
with tempfile.TemporaryDirectory() as tmp:
    for p in sorted((root/'tests').glob('*.cpp')):
        exe=pathlib.Path(tmp)/p.stem
        run(['g++','-std=c++17','-O1','-Iengine/src',str(p),'-o',str(exe)])
        run([str(exe)])
    for name in ['check_registry.py','check_population_prototypes.py','audit_district_objects.py','check_ui_artwork.py','check_startup_index_pack.py','check_asset_trace.py','check_york_prototype_pack.py']:
        run([sys.executable,'tests/'+name])
    java=list((root/'engine/os/android/app/src/main/java').rglob('MaineData.java'))
    assert len(java)==1
    patch=root/'Game-Data'/'patch001.dat'
    if patch.is_file():
        run(['javac','-d',tmp,str(java[0]),str(java[0].with_name('SaveArchive.java')),'tests/Check.java','tests/ImportCheck.java','tests/SaveArchiveCheck.java'])
        for name in ['Check','ImportCheck','SaveArchiveCheck']:
            run(['java','-cp',tmp,'com.alexbatalov.fallout2ce.'+name,'Game-Data'])
    else:
        print('Game-Data/patch001.dat is external and not in this repo; Java archive checks skipped.')
print('Portable preflight passed; Android build and runtime remain unverified.')
