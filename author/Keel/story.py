# SPDX-License-Identifier: MIT
"""Build plain PDX script, sprite bindings and Chinese localisation."""
from pathlib import Path
def save(path,s):
    f=Path('rain')/path
    f.parent.mkdir(exist_ok=True,parents=True)
    f.write_text(s+'\n',encoding='utf-8-sig' if path.endswith('.yml') else 'utf8')
save('descriptor.mod','name="龙骨下的雨"\nversion="1.0"\nsupported_version="4.6.*"')
save('common/on_actions/keelrain.txt','''on_game_start = { events = { keelrain.1 } }
on_single_player_save_game_load = { events = { keelrain.1 } }
on_monthly_pulse = { events = { keelrain.975 } }
on_keelrain_dispatch = { events = { keelrain.1 } }''')
script="""namespace = keelrain
event = {
    id = keelrain.1
    hide_window = yes
    is_triggered_only = yes
    immediate = {
        every_country = {
            limit = { is_ai = no exists = home_planet NOT = { has_country_flag = keelrain_heard } }
            set_country_flag = keelrain_heard
            random_list = {
                50 = { country_event = { id = keelrain.2 } }
                50 = { country_event = { id = keelrain.3 } }
            }
        }
    }
}
"""
loc=['l_simp_chinese:']
def key(k,v):
    loc.append(f' keelrain.{k}:0 "{v}"')
    return 'keelrain.'+str(k)
def event(i,title,body,pic,options):
    global script
    script+=f"""
country_event = {{
    id = keelrain.{i}
    is_triggered_only = yes
    force_open = yes
    title = {key(str(i)+'.title',title)}
    desc = {key(str(i)+'.body',body)}
"""
    if pic:script+=f'    picture = GFX_keelrain_{pic}\n'
    for n,(label,effect) in enumerate(options):
        script+='    option = {\n        name = '+key(f'{i}.o{n}',label)+'\n        '+effect+'\n    }\n'
    script+='}\n'
def next_day(i):
    return 'country_event = { id = keelrain.'+str(i)+' days = 1 }'
for i,p in [(2,'port'),(3,'starboard')]:
    a,b=('长、短','短、长') if i==2 else ('短、长','长、短')
    choices=[('放钩，拖左舱 I。',next_day(6 if i==2 else 7)),('放钩，拖右舱 II。',next_day(7 if i==2 else 6)),
             ('拆掉勘探架，两个都拖。','allow = { resource_stockpile_compare = { resource = minerals value >= 80 } }\n        add_resource = { minerals = -80 }\n        '+next_day(8))]
    event(i,'龙骨下的雨','碎冰敲在船底。打捞员把耳朵贴上龙骨，说雨里有一双手。\\n\\n两只旧舱正在坠落。我们只剩一只拖钩。空舱会照样回放震动，有人值守的舱按旧海员的规矩，要把两段间隔倒过来敲。\\n\\n看灯或听船壳。上方探针先敲，接着左舱，再右舱。每九秒重播。',p,[('抄下间隔，明天再下钩。',next_day(i+2))]+choices)
    event(i+2,'打捞员的袖口',f'她在袖口上用铅笔点了九个黑点。\\n\\n探针　　短、长\\n左舱 I　　{a}\\n右舱 II　  {b}\\n\\n“空舱只会照抄。倒着敲的那只，里头有人。”\\n\\n冰线到了。',None,[('收钩。我们不能冒险。',next_day(9))]+choices)
event(6,'第九扇窗','拖钩收紧时，甲板下传来一阵乱响。\\n\\n那只舱是个门铃。门后拖着一条没有动力的长廊，九扇窗一扇接一扇地亮了。最后一扇里，一个孩子正用汤勺敲暖气管。\\n\\n打捞员要回了自己的勺子。她说她小时候也住过这样的船。','home',[('给长廊接上暖气。','add_resource = { unity = 120 }\n        set_country_flag = keelrain_corridor')])
event(7,'照样奉还','拖上来一台保存完好的回声机。打捞员用扳手敲它，骂它，又把它踢下甲板。\\n\\n另一只舱的轨迹在大气里断了。机修班把回声机拆成九块。最后一块拆下来以前，甲板下又传来一声踢。','lost',[('把零件入库。','add_resource = { minerals = 45 }\n        set_country_flag = keelrain_echo')])
event(8,'一张长桌','两根索子绷成一个窄窄的 V。我们拖回了一台回声机，和它对面整整一条住人的长廊。\\n\\n他们把回声机装在食堂长桌的尽头。最小的孩子每天晚上都去敲两遍。\\n\\n“这样，坐那头的人就不用一个人吃饭了。”','home',[('为那头也摆一副碗筷。','add_resource = { unity = 120 engineering_research = 150 }\n        set_country_flag = keelrain_table')])
event(9,'晴','雨停了。\\n\\n下一班值夜的人在龙骨上发现九个铅笔点。谁也没有擦掉。','lost',[('交班。','set_country_flag = keelrain_silent')])
script += """

event = {
    id = keelrain.975
    hide_window = yes
    is_triggered_only = yes
    trigger = {
        is_multiplayer = yes
        any_country = { is_ai = no exists = home_planet NOT = { has_country_flag = keelrain_heard } }
    }
    immediate = { fire_on_action = { on_action = on_keelrain_dispatch } }
}"""
save('events/keelrain.txt',script)
save('localisation/simp_chinese/keelrain_l_simp_chinese.yml','\n'.join(loc))
gfx='spriteTypes = {\n'
media=[]
for p in ('port','starboard','home','lost'):
    gfx+=f'''    spriteType = {{
        name = "GFX_keelrain_{p}"
        textureFile = "gfx/event_pictures/{p}.dds"
        masking_texture = "gfx/interface/situation_log/event_mask.dds"
        alwaystransparent = yes
    }}
'''
    file=f'"mis/event_videos/{p}.mjf"'
    media.append(f'GFX_keelrain_{p} = '+('{ file = '+file+' loop = yes }' if p in ('port','starboard') else file))
save('interface/keelrain.gfx',gfx+'}')
save('mis/event_media/keelrain.txt','\n'.join(media))