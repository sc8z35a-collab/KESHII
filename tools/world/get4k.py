# fetches 4K versions of the surfaces that are seen from near: Poly Haven (CC0) and ambientCG (CC0)
import json,os,subprocess,zipfile,io,sys
from concurrent.futures import ThreadPoolExecutor
S='/tmp/claude-0/s/409333587856/scratchpad'; A=f'{S}/assets_src'
ph='worn_concrete_floor concrete_wall_008 cracked_concrete_wall dirty_concrete green_metal_rust rusty_metal_02 painted_plaster_wall concrete_floor_painted blue_metal_plate corrugated_iron_03 corrugated_iron_02 wood_table_large rough_linen plastered_wall_04 park_dirt floor_tiles_06'.split()
ac='Rubber002 Rubber004 Metal012 Metal032 Cardboard004 Planks021 MetalWalkway010 WoodFloor051 Wood026 Wood049 Wood066 Wallpaper001A Wallpaper002A Tatami002 Concrete034 Tiles107 Road013B Carpet013 Paper006 Metal038 Terrazzo003'.split()
def get(u,f):
    if not os.path.exists(f): subprocess.run(['curl','-sSfL','--retry','4','-A','texture-fetch/1.0','-o',f+'.p',u],check=True); os.replace(f+'.p',f)
def P(n):
    d=f'{S}/hi/tex/{n}'; os.makedirs(d,exist_ok=True); r=[]
    for k,m in (('diff','diff'),('nor','nor_gl'),('rough','rough'),('ao','ao')):
        if not os.path.exists(f'{A}/tex/{n}/{k}.jpg'): continue
        try: get(f'https://dl.polyhaven.org/file/ph-assets/Textures/jpg/4k/{n}/{n}_{m}_4k.jpg',f'{d}/{k}.jpg')
        except Exception as e: r.append(k)
    return n,r
def C(n):
    d=f'{S}/hi/acg/{n}'; os.makedirs(d,exist_ok=True); z=f'{S}/hi/dl/{n}.zip'
    try: get(f'https://ambientcg.com/get?file={n}_4K-JPG.zip',z)
    except Exception as e: return n,['no 4K']
    with zipfile.ZipFile(z) as Z:
        for i in Z.namelist():
            b=os.path.basename(i)
            if b.endswith('.jpg') and any(k in b for k in('_Color','NormalGL','Roughness','AmbientOcc','Metalness','Opacity')): open(f'{d}/{b}','wb').write(Z.read(i))
    os.remove(z); return n,[]
with ThreadPoolExecutor(6) as p:
    for r in list(p.map(P,ph))+list(p.map(C,ac)): print(*r,flush=True)
print('DONE')
