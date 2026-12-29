import json,subprocess,pathlib
a=json.load(open('build-probe/compile_commands.json'))[0]['arguments'][:-3]
core=pathlib.Path.home()/'AppData/Local/Arduino15/packages/esp32/hardware/esp32/3.3.12/libraries'
a.extend('-I'+str(core/k/'src') for k in ['Network','WiFi','WebServer','Preferences','NetworkClientSecure','Hash'])
a+=['-I'+str(pathlib.Path.home()/'Documents/Arduino/libraries/ESP8266Audio/src'),'-x','c++','SoundKeeper/SoundKeeper.ino','-o','check.o']
a[0]+='.exe'
subprocess.run(a,check=True)
