# 银河网本局来稿

普通作者只改站点。保留原版 on_policy_changed 和原有 gi_news.1。将 war.txt 的国家事件附在 events/gi_news.txt 的同一 namespace 下，在 common/on_actions/contact.txt 追加下行。装配函数已完成这两步，不要重复。

```txt
on_war_beginning = { events = { gi_news.2 } }
```

战争开始会通知多个参战国。只取人类玩家作为进攻领袖的战争，拒绝 AI、被宣战及普通参战。事件不读对象名、军力、隐蔽情报或战争进展。这里说的“宣战”只表示战争开始且本国是主攻，不能推断玩家点击的具体按钮或战争动机。

## 站点作者

先装同版 posttext 发布支持和新闻自动采编。以已生成的主站、原联合程序为输入。以下在装配进程中运行，news 与 voices 目录均在模块搜索路径中。不要给同一信箱另起供稿进程。

```python
import enable, mount
program = mount.peer(enable.enable(original_joint))

def assemble(name, data):
    if name == "galaxyinternet/mis/controls.txt":
        data = enable.feed(data.decode()).encode()
    if name.endswith("/gir4_l_simp_chinese.yml"):
        data = enable.agency(data.decode("utf-8-sig")).encode("utf-8-sig")
    return mount.resource(name, data)
```

开站决议直接沿用 joint.py 的输出。主站装配时将 voices/gir4_l_english.yml 放到 galaxyinternet/localisation/english，和决议的英文文件一同保留。见 [news_feed.py](../playset/news_feed.py)。独立联合供稿程序仍用中文。

若关注页替代通讯社，按新闻模块说明在 mount.resource 之前对主站 GUI 调用 local_agency。皮肤收尾后重算资源、供稿程序和参数摘要。每局独立用户目录、空信箱与新进程，换存档销毁旧进程。仅用于已批准的环境。

## 换一套居民稿

voices.py 中每个枚举对应话题、事实短句、林小满和沈上尉两段创作。两人直接用自己的口吻发言。改文案时请在原生正文框和回复引用中检查可读性。不要把猜测写入事实，也不要拼接未经检查的名称或日志。政策事实交给原新闻程序，战争只在本地报道。采编完成不会再触发居民发言。无事件时保留原站日常帖。

银河动态三处 gir4_heat0 到 gir4_heat2 各绑定 local.hot0 到 local.hot2，按本局事实序号倒排，显示主题。顺序代表新近程度，没有玩家点赞或人口统计含义。原按钮均进当前银河新闻，不提供旧稿检索。林与沈沿用 lin.departure、shen.watch，在帖子和引用处共用。站点页面数不限制事实源，三个可见位置只来自现有样站版式。

验证时关站后改首次接触协议，从本国星球决议开站，检查两条居民发言、银河动态和银河新闻。再关站，以本国主攻宣战，核对新话题在前、前一条政策仍在榜。若原版政策处于冷却，勿绕过游戏规则。事件编号由本机插件递增。
