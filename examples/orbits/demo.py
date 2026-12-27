# SPDX-License-Identifier: MIT
"""Assemble one of the two independent examples without changing the game."""
import sys
from pathlib import Path
from shutil import copytree
from clips import create
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'dialogue'))
from compile_dialogue import compile_rows
from mount import mount

HERE = Path(__file__).resolve().parent

def build(game, scene, mod):
    if scene not in ('gray','tidal'):
        raise ValueError('use gray or tidal')
    mod.mkdir(parents=True,exist_ok=False)
    size=mount(game,mod)
    for sub in ['events','common/on_actions','mis/event_media']:
        (mod/sub).mkdir(parents=True,exist_ok=True)
    (mod/'descriptor.mod').write_bytes(b'name="Dialogue Signals"\nsupported_version="4.6.*"\n')
    (mod/'common/on_actions/signals.txt').write_bytes(b'on_single_player_save_game_load = { events = { signals.1 } }\n')
    event='tidal.1' if scene=='tidal' else 'graygoo.403'
    (mod/'events/signals.txt').write_text('''namespace = signals
event = {
 id = signals.1
 is_triggered_only = yes
 hide_window = yes
 immediate = {
  if = {
   limit = { is_multiplayer = no }
   every_country = { limit = { is_ai = no exists = home_planet }
    log = "SIGNAL_OPEN"
    country_event = { id = '''+event+''' }
   }
  }
 }
}
''',encoding='utf8')
    if scene=='tidal':
        copytree(HERE/'tidal',mod,dirs_exist_ok=True)
        script=mod/'events/tidal.txt'
    else:
        script=game/'events/gray_goo_events.txt'
    declaration=(HERE/(scene+'.txt')).read_text('utf8')
    create(mod/'mis/event_videos',declaration,size)
    rows=compile_rows(script.read_text('utf-8-sig'),declaration,mod)
    (mod/'mis/event_media/signals.txt').write_bytes(rows.encode())

if __name__=='__main__':
    game,scene,mod=sys.argv[1:]
    build(Path(game),scene,Path(mod))
