# SPDX-License-Identifier: MIT
def voices(fact):
    topic, flash, lin, shen = {
        "cautious": ("首次接触转谨慎", "本国改用谨慎首次接触协议。",
                     "改成谨慎接触了。等我们想好开场白，对面还在听吗？",
                     "谨慎点好。先听清对方说什么，再让船员回话。"),
        "proactive": ("首次接触转积极", "本国改用积极首次接触协议。",
                      "终于能主动打招呼了！第一封信能捎张地球的照片吗？",
                      "主动接触我没意见。谁来告诉前哨，哪些坐标不能发？"),
        "attack_allowed": ("首次接触允许攻击", "本国允许攻击未知目标。", "碰到陌生舰船，还是先看清楚吧。", "开火前先确认目标。"),
        "declared": ("本国对外宣战", "本国已向他国宣战。",
                     "宣战了。我只想知道，跑远航的家人还能按时回来吗？",
                     "我支持这次宣战。希望舰队先把民船的航路护好。"),
    }[fact["value"]]
    return dict(hot=topic, flash=flash, lin=lin, shen=shen)

def bulletin(history):
    cards = {}
    for i in range(3):
        lines = ['暂无本局话题' if not i else '—']
        if i < len(history):
            item = history[-1-i]
            lines = [voices(item)['hot']]
        cards[f'local.hot{i}'] = lines
    if history:
        copy = voices(history[-1])
        for channel, key in [('lin.departure', 'lin'), ('shen.watch', 'shen')]:
            cards[channel] = [copy[key]]
    return cards
