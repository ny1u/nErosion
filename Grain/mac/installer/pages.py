from pathlib import Path
import sys

dest = Path(sys.argv[1])
pages = {
    'en': [
        ('VST3 + Audio Unit', 'Quit your DAW. Choose your formats and install folders on the Installation Type screen. Keep the default paths for automatic discovery.',
         'VST3', 'Ableton Live, FL Studio, REAPER', 'Audio Unit', 'Logic Pro, GarageBand'),
        ('Ready to make music', 'Open your DAW and add an audio effect to a track.',
         'Find nErosion', 'Look for ny1u in your audio effects list.', 'Missing the effect?', 'Rescan your plug-ins and restart the DAW.')],
    'ru': [
        ('VST3 + Audio Unit', 'Закройте DAW. На шаге «Тип установки» выберите форматы и папки. Для автоматического поиска плагинов оставьте стандартные пути.',
         'VST3', 'Ableton Live, FL Studio, REAPER', 'Audio Unit', 'Logic Pro, GarageBand'),
        ('nErosion установлен', 'Откройте DAW и добавьте аудиоэффект на дорожку.',
         'Где найти nErosion', 'В списке эффектов выберите производителя ny1u.', 'Эффект не появился?', 'Обновите список плагинов и перезапустите DAW.')]
}
for loc, strings in pages.items():
    folder = dest / (loc + '.lproj')
    folder.mkdir()
    for page,(title,copy,first,a,second,b) in zip(('welcome','conclusion'),strings):
        html = f"""<!doctype html><html lang="{loc}"><head><meta charset="utf-8">
<style>body{{font:14px Helvetica;margin:0}}p{{margin:13px 0}}h2{{font:bold 23px Helvetica;margin:14px 0 8px}}</style></head>
<body><h2>{title}</h2><p>{copy}</p>
<p><b>{first}</b><br>{a}</p><p><b>{second}</b><br>{b}</p>
<p style="font:bold 11px Helvetica">nErosion 1.0.0 &nbsp; / &nbsp; Apple Silicon &nbsp; / &nbsp; macOS 12+</p></body></html>"""
        (folder/(page+'.html')).write_text(html,encoding='utf-8')
