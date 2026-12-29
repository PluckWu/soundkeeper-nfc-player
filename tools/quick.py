"""Incremental sketch rebuild using Arduino's precompiled libraries and board flags."""
import json,subprocess,sys,shutil
from pathlib import Path
name=sys.argv[1]
standalone='--standalone' in sys.argv[2:]
base=Path('build-probe')
dest=Path('build-'+name+('-standalone' if standalone else ''));dest.mkdir(exist_ok=True)
a=json.load(open(base/'compile_commands.json'))[0]['arguments'][:-3]
a[0]+='.exe'
if standalone:a.append('-DSTANDALONE_MODE=1')
target=str(dest/(name+'.ino'))
extras=[]
if name=='SoundKeeper':
 from concurrent.futures import ThreadPoolExecutor
 core=Path.home()/'AppData/Local/Arduino15/packages/esp32/hardware/esp32/3.3.12/libraries'
 libs=[core/k/'src' for k in ['Network','WiFi','WebServer','Preferences','Hash','ESPmDNS']]
 helix=Path.home()/'Documents/Arduino/libraries/ESP8266Audio/src'
 a+=['-I'+str(p) for p in libs+[helix,core/'NetworkClientSecure/src']]
 files=[p for d in libs+[helix/'libhelix-mp3'] for p in d.rglob('*') if p.suffix in ['.cpp','.c']]
 def compile_lib(f):
  obj=dest/('fast-'+f.name+'.o')
  if not obj.exists():
   cmd=a if f.suffix=='.cpp' else [v.replace('g++.exe','gcc.exe').replace('cpp_flags','c_flags') for v in a]
   subprocess.run(cmd+[str(f),'-o',str(obj)],check=True)
  return str(obj)
 with ThreadPoolExecutor(6) as pool:extras=list(pool.map(compile_lib,files))
subprocess.run(a+['-x','c++',name+'/'+name+'.ino','-o',target+'.o'],check=True)
sdk=Path.home()/'AppData/Local/Arduino15/packages/esp32/tools/esp32-libs/3.3.12'
tool=sdk.parents[1]/'esptool_py/5.3.1/esptool.exe'
flags=[f'-L{sdk/d}' for d in ['lib','ld','dio_qspi']]
flags+=['-Wl,--wrap='+w for w in 'esp_panic_handler esp_bt_mem_release esp_bt_controller_mem_release _ZN4chip11DeviceLayer8Internal10ESP32Utils13InitWiFiStackEv _Z21esp_matter_mem_callocjj _Z22esp_matter_mem_reallocPvj _Z19esp_matter_mem_freePv'.split()]
objs=[str(p) for p in (base/'libraries').rglob('*.o') if 'ESP8266Audio' not in p.parts or 'libhelix-mp3' in p.parts]
args=[a[0],'-Wl,--Map='+target+'.map',*flags,f'@{sdk}/flags/ld_flags',f'@{sdk}/flags/ld_scripts','-Wl,--start-group',target+'.o',*objs,*extras,str(base/'core/core.a'),f'@{sdk}/flags/ld_libs','-Wl,--end-group','-Wl,-EL','-o',target+'.elf']
subprocess.run(args,check=True)
subprocess.run([str(tool),'--chip','esp32','elf2image','--flash-mode','dio','--flash-freq','80m','--flash-size','4MB','--elf-sha256-offset','0xb0','-o',target+'.bin',target+'.elf'],check=True)
assert Path(target+'.bin').stat().st_size<=3145728
if name!='probe':
 for ext in ['.bootloader.bin','.partitions.bin']:shutil.copy(base/('probe.ino'+ext),target+ext)
 shutil.copy(base/'boot_app0.bin',dest)
print('Ready:',target,Path(target+'.bin').stat().st_size)


