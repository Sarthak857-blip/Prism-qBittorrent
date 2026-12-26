from pathlib import Path
import hashlib
# Private, synthetic byte patterns only. No tracker or web seed.
base=Path('showcase')
(base/'files').mkdir(exist_ok=True,parents=True)
for i,(name,n,completed) in enumerate([('Aurora • Night timelapse.mkv',384,174),('Coastal survey — raw data.zip',114,114),('Open studio samples.flac',196,0),('Orion reference library.tar',590,486),('Field recordings 01.wav',146,80),('Landscape textures.zip',925,925),('Atlas volume 02.pdf',226,175)]):
 b=name.encode()
 piece=(bytes([i+65])*65536)
 torrent=b'd4:infod6:lengthi%de4:name%d:'%(n*len(piece),len(b))+b+b'12:piece lengthi%de6:pieces%d:'%(len(piece),20*n)+hashlib.sha1(piece).digest()*n+b'7:privatei1eee'
 (base/f'{i}.torrent').write_bytes(torrent)
 if completed:
  with open(base/'files'/name,'wb') as f:
   for x in range(completed):f.write(piece)
   f.truncate(n*len(piece))
