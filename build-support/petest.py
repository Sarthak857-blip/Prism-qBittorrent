import pefile
from pathlib import Path as P
import shutil
d=P('portable');d.mkdir(exist_ok=True)
qt=P('win/ucrt64/share/qt6/plugins')
for folder,names in {'platforms':['qwindows'],'imageformats':['qsvg','qjpeg','qgif','qico'],'iconengines':['qsvgicon'],'styles':['qmodernwindowsstyle'],'sqldrivers':['qsqlite'],'networkinformation':['qnetworklistmanager'],'tls':['qschannelbackend','qopensslbackend','qcertonlybackend']}.items():
 (d/folder).mkdir(exist_ok=True)
 for n in names:
  f=qt/folder/(n+'.dll')
  if f.exists():shutil.copy(f,d/folder/f.name)
b={f.name.lower():f for f in P('win/ucrt64/bin').glob('*.dll')}
todo=list(d.glob('*/*.dll')) + [b[x.lower()+'.dll'] for x in ['Qt6Widgets','Qt6Xml','libtorrent-rasterbar']]
if P('buildw/qbittorrent.exe').exists():
 shutil.copy('buildw/qbittorrent.exe',d/'qbittorrent.exe')
 todo.append(d/'qbittorrent.exe')
seen=set()
miss=set()
while todo:
 f=todo.pop()
 if f.name.lower() in seen:continue
 seen.add(f.name.lower())
 if f.name.lower() in b:shutil.copy(f,d/f.name)
 pe=pefile.PE(str(f),fast_load=True)
 pe.parse_data_directories(directories=[1])
 for i in pe.DIRECTORY_ENTRY_IMPORT:
  n=i.dll.decode().lower()
  if n in b:todo.append(b[n])
  elif not n.startswith(('api-ms','ext-ms')):miss.add(n)
print('External:',sorted(miss))
print('DLLs:',len(seen))
