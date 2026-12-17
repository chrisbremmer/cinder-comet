"""Build a local Binjgb preview with the exact native cartridge."""
from pathlib import Path
import argparse, json, shutil, hashlib
parser=argparse.ArgumentParser()
parser.add_argument('--data',type=Path,default=Path.home()/'Library/Application Support/modretro-chromatic/toolchain/.local/vendor/gb-studio/appData')
data=parser.parse_args().data
rom=Path('dist/cinder-comet.gbc')
web=Path('build/web')
shutil.copytree(data/'webTemplates/binjgb',web,dirs_exist_ok=True)
shutil.copytree(data/'wasm/binjgb',web/'js',dirs_exist_ok=True)
page=web/'index.html'
html=page.read_text()
for key,value in dict(PROJECT_NAME='Cinder Comet',AUTHOR='',COLORS_HEAD='<style>body{background:#100d20}</style>',PROJECT_HEAD='').items():
    html=html.replace('___'+key+'___',value)
page.write_text(html)
(web/'rom').mkdir(exist_ok=True)
cart=web/'rom'/rom.name
shutil.copyfile(rom,cart)
print(hashlib.sha256(cart.read_bytes()).hexdigest())
controls=dict(up=['ArrowUp','w'],down=['ArrowDown','s'],left=['ArrowLeft','a'],right=['ArrowRight','d'],a=['z','j','Alt'],b=['x','k','Control'],start=['Enter'],select=['Shift'])
(web/'gbstudio.json').write_text(json.dumps(dict(version=1,rom='rom/'+rom.name,project=dict(name='Cinder Comet',author=''),colorCorrection='none',customControls=controls)))
