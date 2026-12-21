from base64 import b64encode
from pathlib import Path
import sys
dest = Path(sys.argv[1])
banner = b64encode((dest/'banner.png').read_bytes()).decode()
(dest/'banner.png').unlink()
pages = {
    'en': [
        ('Install nErosion', 'Quit your audio apps before continuing. This installer adds both plug-in formats for all users on this Mac.',
         '<b>VST3</b> &nbsp; Live, FL Studio, REAPER<br><b>Audio Unit</b> &nbsp; Logic Pro, GarageBand'),
        ('Ready to make music', 'Open your DAW and look for <b>ny1u</b> in the audio effects list. Select <b>nErosion</b>.',
         'If the effect is missing, rescan your plug-ins and restart the DAW.')],
    'ru': [
        ('Установка nErosion', 'Закройте музыкальные программы. Оба формата плагина будут доступны всем пользователям этого Mac.',
         '<b>VST3</b> &nbsp; Live, FL Studio, REAPER<br><b>Audio Unit</b> &nbsp; Logic Pro, GarageBand'),
        ('nErosion установлен', 'Откройте список аудиоэффектов в своей DAW. Найдите производителя <b>ny1u</b> и выберите <b>nErosion</b>.',
         'Если эффект не появился, обновите список плагинов и перезапустите DAW.')]
}
for loc, strings in pages.items():
    folder = dest / (loc + '.lproj')
    folder.mkdir()
    for page,(title,copy,extra) in zip(('welcome','conclusion'),strings):
        html = f"""<!doctype html><html lang="{loc}"><head><meta charset="utf-8">
<style>body{{font:13px Helvetica;margin:0}}p{{margin:9px 0}}h2{{font:bold 17px Helvetica;margin:12px 0 5px}}</style></head>
<body><img width="360" height="103" alt="nErosion by ny1u" src="data:image/png;base64,{banner}">
<h2>{title}</h2><p>{copy}</p><p>{extra}</p><p style="color:#c43b87;font:bold 11px Helvetica">1.0.0 &nbsp; / &nbsp; Apple Silicon &nbsp; / &nbsp; macOS 12+</p></body></html>"""
        (folder/(page+'.html')).write_text(html,encoding='utf-8')
