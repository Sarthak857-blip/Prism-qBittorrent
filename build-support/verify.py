from pathlib import Path
import pefile
d=Path('portable')
files={p.name.lower():p for p in [*d.rglob('*.dll'),d/'qbittorrent.exe'] if p.exists()}
exports={}
missing=[]
for f in files.values():
 pe=pefile.PE(str(f),fast_load=True,max_symbol_exports=100000)
 pe.parse_data_directories(directories=[0])
 exports[f.name.lower()]={i.name for i in getattr(getattr(pe,'DIRECTORY_ENTRY_EXPORT',None),'symbols',[])}
for f in files.values():
 pe=pefile.PE(str(f),fast_load=True,max_symbol_exports=100000)
 assert pe.FILE_HEADER.Machine==0x8664
 pe.parse_data_directories(directories=[1])
 for i in pe.DIRECTORY_ENTRY_IMPORT:
  n=i.dll.decode().lower()
  if n in exports:
   for imp in i.imports:
    if imp.name and imp.name not in exports[n]:missing.append((f.name,n,imp.name))
print(len(files),'PEs, unresolved imports in bundle:',len(missing))
for e in missing[:10]:print(str(e)[:190])
assert not missing
