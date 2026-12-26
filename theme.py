from pathlib import Path as P
import json,re,subprocess
themes={'Violet':['#9260ff','#c8abff','#332456','#6939c6','#211a3b'],'Azure':['#3e8aff','#91caff','#1b365e','#185bc6','#122443'],'Crimson':['#fc4366','#ff939e','#532134','#b52446','#311628']}
icons={'filter-all':'layout-grid','downloading':'arrow-down-to-line','upload':'arrow-up-from-line','uploading':'arrow-up-from-line','checked-completed':'circle-check','torrent-start':'play','stopped':'square','torrent-stop':'square','filter-active':'activity','filter-inactive':'moon','filter-stalled':'circle-pause','stalledUP':'arrow-up-circle','stalledDL':'arrow-down-circle','force-recheck':'refresh-cw','set-location':'folder-input','error':'circle-alert','insert-link':'link-2','list-add':'plus','list-remove':'trash-2','configure':'settings','object-locked':'lock-keyhole','torrent-creator':'file-plus-2','folder-remote':'layers','edit-find':'search','application-rss':'rss','help-contents':'book-open','go-top':'chevrons-up','go-up':'chevron-up','go-down':'chevron-down','go-bottom':'chevrons-down','view-statistics':'chart-no-axes-combined','view-categories':'folder','directory':'folder','tags':'tags','trackers':'radio','download':'arrow-down','view-refresh':'refresh-cw','plugins':'blocks','speedometer':'gauge','pause-session':'pause','slow':'turtle','slow_off':'rabbit','torrent-magnet':'magnet','ratio':'scale','edit-rename':'pencil','checked':'check','chart-line':'chart-line','queued':'list-ordered','browser-cookies':'cookie','trackerless':'unlink'}
icons.update({'prism-queue':'list-ordered','prism-drive':'hard-drive','prism-palette':'swatch-book','prism-inbox':'folder-down','preferences-desktop':'panels-top-left','preferences-bittorrent':'network','network-connect':'cable','preferences-webui':'monitor','preferences-advanced':'settings-2','help-about':'info','peers':'users','network-server':'server','checked':'check','folder-open':'folder-open','prism-arrow':'chevron-down','preferences-search':'search','prism-check':'check'})
root=P('src/gui/prism')
root.mkdir(exist_ok=True)
for name,(edge,light,deep,pick,rail) in themes.items():
 d=root/name
 (d/'icons').mkdir(parents=True,exist_ok=True)
 qss=P('theme.qss').read_text()
 for s in ('edge','light','deep','pick','rail','name'):qss=qss.replace('@'+s,locals()[s])
 (d/'stylesheet.qss').write_text(qss)
 colors=dict(Window='#0d1120',WindowText='#e5e9f6',Base='#0d1220',AlternateBase='#131928',ToolTipBase='#202538',ToolTipText='#ffffff',Text='#e8edff',BrightText='#ffffff',Highlight=pick,HighlightedText='#ffffff',Button='#1b2236',ButtonText='#edf0ff',Link=light,LinkVisited='#90b9f4',Light='#4b5570',Midlight='#364059',Mid='#30384e',Dark='#131a2b',Shadow='#060a13')
 colors={'Palette.'+k:v for k,v in colors.items()}
 for t in ['WindowText','Text','ButtonText','HighlightedText','ToolTipText','BrightText']:colors['Palette.'+t+'Disabled']='#838ca6'
 for k in re.findall(r'TransferList\.\w+',P('src/gui/uithemecommon.h').read_text()):
  colors[k]=('#fb889f' if ('Error' in k or 'Missing' in k) else '#a4aec4' if 'Stopped' in k else '#e9bd79' if 'Checking' in k or 'Queued' in k else '#54dac4' if 'Uploading' in k else light)
 colors.update({'Log.Warning':'#ffc67c','Log.Critical':'#ff9aa9','Log.Info':'#98ceff','Log.Normal':'#e6edff','Log.TimeStamp':'#9ca7c1','RSS.ReadArticle':'#a6b0c7','RSS.UnreadArticle':'#f1f5ff'})
 (d/'config.json').write_text(json.dumps({'colors':colors},indent=4)+'\n')
 for k,v in icons.items():
  p=P('node_modules/lucide-static/icons/'+v+'.svg')
  if not p.exists(): print('missing',v);continue
  c={'prism-check':'#ffffff','list-add':'#ffffff','torrent-start':'#64dfc4','list-remove':'#ff8397','error':'#ff8397','downloading':light,'upload':'#6bdac1','checked-completed':'#77caff','download':light}.get(k,'#cbd4eb')
  (d/'icons'/(k+'.svg')).write_text(p.read_text().replace('currentColor',c).replace('stroke-width="2"','stroke-width="1.7"'))
 def qrc(files,base):return '<RCC>\n    <qresource prefix="/">\n'+''.join('        <file>'+p.relative_to(base).as_posix()+'</file>\n' for p in sorted(files) if p.is_file() and p.suffix!='.qrc' and p.name!='LICENSE-Lucide')+'    </qresource>\n</RCC>\n'
 (d/'theme.qrc').write_text(qrc(d.rglob('*'),d))
 subprocess.run(['rcc','-binary',str(d/'theme.qrc'),'-o','Prism-'+name+'.qbtheme'],check=True)
(root/'prism.qrc').write_text(qrc(root.rglob('*'),root).replace('prefix="/"','prefix="/prism"'))
