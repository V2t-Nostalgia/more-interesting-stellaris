# SPDX-License-Identifier: MIT
"""Copy for a single verified domestic event. No audience telemetry."""
def voices(fact):
    topic, flash, lin, shen = {
        "cautious": ("首次接触转谨慎", "本国改用谨慎首次接触协议。",
                     "改成谨慎接触了。等我们想好开场白，对面还在听吗？",
                     "谨慎点好。先听清对方说什么，再让船员回话。"),
        "proactive": ("首次接触转积极", "本国改用积极首次接触协议。",
                      "终于能主动打招呼了！第一封信能捎张地球的照片吗？",
                      "主动接触我没意见。谁来告诉前哨，哪些坐标不能发？"),
        "declared": ("本国对外宣战", "本国已向他国宣战。",
                     "宣战了。我只想知道，跑远航的家人还能按时回来吗？",
                     "我支持这次宣战。希望舰队先把民船的航路护好。"),
    }[fact["value"]]
    return dict(hot=topic, flash=fact["date"] + " " + flash, lin=lin, shen=shen)

import re

DECLARATION = re.compile(
    rb"\[\d\d:\d\d:\d\d\]\[effect_impl\.cpp:\d+\]: "
    rb"\[([0-9]{4}\.[0-9]{1,2}\.[0-9]{1,2})\] Log effect, file: "
    rb"events/gi_news\.txt line: [0-9]+\. GI_NEWS declared country=([0-9a-f]{8})\r?\n"
)


def events(stream, policy_row, country):
    for index, row in enumerate(stream, 1):
        if match := policy_row.fullmatch(row):
            source, kind, value = 'on_policy_changed', 'first_contact_protocol', match[2].decode()
        elif match := DECLARATION.fullmatch(row):
            source, kind, value = 'on_war_beginning', 'war', 'declared'
        else:
            continue
        if type(country) is not int or not 0 <= country < 0xffffffff or int(match.groups()[-1], 16) != country:
            continue
        date = match[1].decode()
        _, m, d = map(int, date.split('.'))
        if 1 <= m <= 12 and 1 <= d <= 30:
            yield dict(id=index, date=date, source=source, kind=kind, value=value)


def bulletin(history):
    cards = {}
    for i in range(3):
        lines = ['暂无本局话题' if not i else '—']
        if i < len(history):
            item = history[-1-i]
            lines = [voices(item)['hot'], item['date']]
        cards[f'local.hot{i}'] = lines
    if history:
        copy = voices(history[-1])
        for channel, key in [('lin.departure', 'lin'), ('shen.watch', 'shen')]:
            cards[channel] = [copy[key]]
    return cards
