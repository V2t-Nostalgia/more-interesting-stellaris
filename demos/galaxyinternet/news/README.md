# 银河新闻 · 本国首次接触协议

这是一个单机、简中、每局一条的作者样例。收到本国首次接触协议改为谨慎或积极的第一条通报后，点击刷新读取快讯。正文第二行取自 4.6.2 原版政策的固定效果。它表示政策提供的加成，不代表测得的最终数值。改过政策数值的模组应同步修改 responder.py 的 COPY。

## 配置

使用 Python 3.11 或更高版本。在本目录运行以下命令。SITE 指向带有 gir4.1、gir4_refresh_lin 和 mis/controls.txt 的 GalaxyInternet 双帖样站根目录。DEST 是不存在的独立目录。

```powershell
python -B test_news.py
python -B edition.py SITE DEST
```

将副本站点作为单独 Mod 使用，不同时加载原站。按 [posttext 作者说明](../../../examples/posttext/README.md) 安装匹配的宿主与插件，使用宿主认可的副本文件清单。站点资源和宿主需另备。副本只绑定首页第一格，沿用原版刷新选项。其余示例内容不作为报道依据。

## 一次运行

使用全新的单机用户目录和本场私有空信箱。每场只加载一个世界。LOG 是本次启动创建的 logs/game.log，BOX 是本次 posttext 的 mis/mailbox。两个程序分别在本地终端运行。启动应答程序后进入样站，待本局日志创建后启动筛选器。

```powershell
python -B -X utf8 responder.py BOX
python -B source.py LOG BOX
```

第一次访问会收到无稿提示。通过游戏的政策界面更改协议，等筛选器写完 contact.fact 并退出，在首页刷新。若无服务，保留底文或上次成功的文本。关闭游戏时停止两个程序，再次读档需重新隔离日志和信箱。不要把旧日志移入新会话。此例未处理同进程读档或联机。

## 作者接口

- contact.txt 追加原版 on_policy_changed。gi_news.txt 只认单机人类国家、对应政策与新政策旗标。无模拟写入。
- source.py 只匹配指定事件文件的完整日志行，日期来自引擎前缀。它在本机接触日志，供稿进程只需访问私有信箱。日志格式改变会漏报。仅使用可信的独立输入，日志没有身份认证。
- contact.fact 只有一行 ASCII，例如 `cautious 2242.2.30` 加 LF。类型只能是 cautious 或 proactive。游戏每月 30 天。无国家 ID、对象或其他日志字段。
- responder.py 的 report 只做确定性排版。请求和应答沿用 news.contact 频道与原请求号。两行纯文本仅供本地显示，后端无游戏命令、脚本求值或网络连接。
- 换题材时同步改原版条件、筛选白名单、事实校验和文案，保留无稿对照。移除副本并关闭本地程序即可撤回。
