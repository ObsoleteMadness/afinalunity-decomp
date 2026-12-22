"""Load a saved game in the DOS build and photograph the scene (about 35 s).

  python tools/src/dos_load_save.py [OVL] [--save build/saves/w04_s01.sav]
Restarts the DOSBox of build/dos_run/rerun.ps1 with OVL (default build/dos_link/trek.exe; pass the original STTNG.OVL for a control run), copies
the save to slot 1, loads it through Esc > LOAD and writes build/dos_run/scene.png.  Look at the picture: a crash leaves it black, and
the DOS/4GW register dump is only visible with `STTNG > C:\\OUT.TXT` in trek.conf.  Code loads at linear 0x200000 (dump EIP - 0x200000 =
segment 1 offset in build/dos_link/trek.map), data at 0x2de000."""
import sys,os,time,json,subprocess,urllib.request
os.environ['DOSBOX_API_URL']='http://127.0.0.1:8386'
import argparse,shutil
ap=argparse.ArgumentParser(description=__doc__,formatter_class=argparse.RawDescriptionHelpFormatter); ap.add_argument('ovl',nargs='?'); ap.add_argument('--save',default='build/saves/w04_s01.sav'); o=ap.parse_args()
shutil.copyfile(o.save,'build/dos_run/STTNG/SAVEGAME/SAVEGAME.1')
a=['powershell','-NoProfile','-ExecutionPolicy','Bypass','-File','build/dos_run/rerun.ps1']+(['-Ovl',os.path.abspath(o.ovl)] if o.ovl else [])
subprocess.run(a,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL); print('pid',open('build/dos_run/rerun.pid').read().strip(),flush=True); time.sleep(3)
T=os.path.expandvars(r"%LOCALAPPDATA%\dosbox-automation\webserver\api_token")
def req(p,d=None):
    q=urllib.request.Request('http://127.0.0.1:8386/api/v1/'+p,json.dumps(d).encode() if d is not None else None,{'Authorization':'Bearer '+open(T).read().strip(),'Content-Type':'application/json'})
    return urllib.request.urlopen(q,timeout=10).read()
def seq(*e): req('input/sequence',{'events':list(e)})
def key(k): seq(dict(type='key',key='KBD_'+k,pressed=True),dict(type='key',key='KBD_'+k,pressed=False,delay_ms=150))
def click(x,y): seq(dict(type='mouse_move',x_rel=-4000,y_rel=-4000),dict(type='mouse_move',x_rel=x,y_rel=y,delay_ms=250),dict(type='mouse_button',button='left',pressed=True,delay_ms=400),dict(type='mouse_button',button='left',pressed=False,delay_ms=200))
import io
from PIL import Image
def shot(): return Image.open(io.BytesIO(req('video/frame'))).convert('RGB')
def px(im,x,y): return im.getpixel((x*im.width//640,y*im.height//480))
bridge=lambda im: sum(px(im,540,470))>120 and sum(px(im,20,360))>100 and sum(px(im,330,200))>60 and im.width>=640 and abs(px(im,625,430)[0]-px(im,625,430)[1])<12 and px(im,625,430)[0]>40
menu=lambda im: px(im,180,264)[2]>180 and px(im,180,264)[0]<80 and px(im,440,264)[2]>180
t0=time.time()
def wait(f,limit,act=None,every=4):
    global im
    last=0
    while time.time()-t0<limit:
        im=shot()
        if f(im): return True
        if act and time.time()-last>every: act(); last=time.time()
        time.sleep(0.5)
    im.save('build/dos_run/scene.png'); print('timeout',f); sys.exit(1)
wait(menu,90,lambda: key('esc'),5); print('menu',flush=True,*[round(time.time()-t0)])
time.sleep(1); click(210,264); time.sleep(3); click(220,68); t1=time.time()
while time.time()-t1<45:
    time.sleep(1); im=shot(); small=im.resize((32,24)); lit=sum(small.convert("RGB").tobytes())/(32*24*3)
    if lit>25 and not menu(im): print('scene after',round(time.time()-t1)); break
time.sleep(1); shot().save('build/dos_run/scene.png'); print('done',round(time.time()-t0))
