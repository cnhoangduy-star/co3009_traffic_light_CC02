from pathlib import Path
import subprocess,sys,os,shutil,itertools
r=Path(__file__).resolve().parents[1]; t=r/'tests'; out=t/'build';out.mkdir(exist_ok=True)
src=r/'Core/Src'; mock=t/'mock/mock_hal.c'
sets={'scheduler':['scheduler'], 'swtimer':['software_timer'], 'button':['button'], 'traffic':['traffic_light','led'], 'lcd':['lcd'], 'dht20':['dht20'], 'display':['display','lcd'], 'system':[p.stem for p in src.glob('*.c') if p.stem not in ['main','stm32f1xx_it','stm32f1xx_hal_msp','system_stm32f1xx','syscalls','sysmem']]}
names=[a for a in sys.argv[1:] if not a.startswith('--')] or list(sets)
sets['tuning']=['fsm_tuning']
sets['interlock']=['lights','global','traffic_light','debug_log']
if len(sys.argv)==1: names=list(sets)
if '--bridge' in sys.argv: sets['circuit_bridge']=sets['system']; names=['circuit_bridge']
perms=list(itertools.permutations(range(4))) if '--permutations' in sys.argv else [None]
if '--permutations' in sys.argv: names=['traffic','system']
compiler=os.environ.get('HOST_CC') or shutil.which('gcc') or 'C:/msys64/mingw64/bin/gcc.exe'
for perm in perms:
 for name in names:
  files=[t/(f'{name}.c' if name=='circuit_bridge' else f'test_{name}.c')]+[src/f'{s}.c' for s in sets[name]]
  if name not in ['scheduler','swtimer','tuning']:files.append(mock)
  if name=='display':files.append(t/'fakes/fake_app_state.c')
  exe=out/(f'{name}.exe' if name=='circuit_bridge' else f'test_{name}.exe')
  cmd=[compiler,'-std=c11','-Wall','-Wextra','-Werror','-Wno-unused-parameter','-g','-O0','-D__MAIN_H','-include',str(t/'mock/main.h'),'-I'+str(t/'mock'),'-I'+str(r/'Core/Inc'),'-o',str(exe)]+list(map(str,files))
  if perm is not None:
   cmd += [f'-DTL_CODE_{k}={v}u' for k,v in zip(['OFF','RED','GREEN','AMBER'],perm)] + [f'-DTL_BOOT_CODE={perm[1]}u']
  subprocess.run(cmd,check=True)
  if name!='circuit_bridge': subprocess.run([str(exe)],check=True)
  else: print('Bridge built:',exe)
