from pathlib import Path
import base64,json
def enc(f):return base64.b64encode(Path(f).read_bytes()).decode()
games=[enc(f'{d}/{g}.gbc') for d in ['games','classic'] for g in ['Euchre','Cribbage']]
page=Path('template.html').read_text().replace('%%LIB%%',Path('binjgb.js').read_text()).replace('%%WASM%%',enc('binjgb.wasm')).replace('%%ROMS%%',json.dumps(games)).replace('%%LICENSE%%',Path('LICENSE.binjgb').read_text())
Path('dist').mkdir(exist_ok=True)
Path('dist/PocketTable.html').write_text(page)
