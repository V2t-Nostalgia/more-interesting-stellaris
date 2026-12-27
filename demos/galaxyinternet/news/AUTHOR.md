# 给银河通讯社接一个写稿程序

先装支持同号更新的 posttext 示例（源码含 examples/posttext/sample/publish.py，插件也要重编）。从本目录执行，OUT 选一个不存在的目录。

~~~powershell
python -B joint.py ../base/mod/galaxyinternet ../base/posts.py OUT
python -B enable.py OUT
python -B -X utf8 service.py --model fixture --style brief --delay 1
~~~

第三条在独立终端运行，提供有稿号的模拟稿，用来验证接口。另开一个终端，在单机启动器为本次测试建好专用目录后运行下行。BOX 代表本局的 ROOT/game/mis/mailbox，政策通报在同一 ROOT 的 userdir/logs/game.log。

~~~powershell
python -I -B -u -X utf8 OUT/responder.py BOX --until-eof
~~~

装配时用 OUT/site 和 OUT/responder.py 替换原示例副本，重新核准文件清单。沿用单机许可和联机保护。由启动器保持标准输入打开并消费输出，退局关闭进程。每个世界都要用新进程、新日志、新信箱。不要复用历史目录。示例仅面向单机单世界。玩家无需制造请求文件或准备测试存档。

打开原版外交政策，改首次接触协议并确认。即使从未看过新闻，供稿程序也会打印采编请求、快讯和成稿。联合版的新闻、本地首帖和该帖引用共用 news.contact。已有订阅时通过 publish 原子替换同号 .latest，首封 .sent 保留。还没订阅时，首次取件直接返回当时最新版。装了动态关注页的作者可在打包前对界面文本调用 enable.local_agency，将本地首格改作通讯社试验位，会替换原样帖。

## 接入自己的生成器

在可信的本机环境中，把第三条命令换为下行。MODEL、PORT 用获准的模型名称和本机兼容端口替换。先确认服务实际的数据去向，本机入口不保证本机推理。省略 --chat-port 时使用本地 generate 接口。没有模型可直接停用服务，快讯仍会刊出。

~~~powershell
python -B -X utf8 service.py --model MODEL --chat-port PORT --style "简洁的通讯社电讯"
~~~

也可以换掉整个服务。仅监听本机回环 18748，接受 POST /v1/news 的 UTF-8 JSON。下面两段为示意。

~~~json
{"session":"11111111111111111111111111111111","request":"22222222222222222222222222222222","facts":[{"id":9,"date":"2210.1.1","source":"on_policy_changed","kind":"first_contact_protocol","value":"cautious"}]}
~~~

~~~json
{"session":"11111111111111111111111111111111","request":"22222222222222222222222222222222","lines":["2210年1月1日，本国首次接触协议改为谨慎。","政策生效后十年内不能再次调整。"]}
~~~

session 随进程生成，id 为本局日志行号，date 为游戏日期。只采信 gi_news.1 对本国玩家的谨慎或积极通报。打开网站不产生新选题。原始行只留本机。向模型仅传日期和协议中文名。示例提示词为“首句以年月日开头，写明首次接触协议及新选择。次句说明政策生效后十年内不能再次调整。不要虚构已接触的文明、动机或后果。只返回含 lines 数组的 JSON。”完整提示见 service.PROMPT。十年依据原版确认框，改变规则的 Mod 应同步改提示和验证。

回件原样带回两个标识。两行纯文本，每行 1 至 32 字，实际宽度请用目标字体检查。拒绝控制码、换行、模板、日期或选择不符的稿件。模型适配另检查次行含“十年”。这些是格式和关键词检查，不能证明任意模型所写都正确。

## 继续加来源

在游戏脚本里先筛单机、本国和玩家可见条件，仅输出稳定枚举。仿照 desk.facts 严格匹配完整来源路径和行尾，给新题独立转换和校验。未批准的题材留在本地。主循环每轮调用 desk.tick()，仅在稿版变化时返回包含 session、fact、stage、channel、lines 的字典。热榜和居民反响只消费 stage 为 flash 的 fact，避免把 story 算作第二件事。浏览只读 desk.poll 的当前版本。

试验实现按日志大小变化重读文件，使用最近一条政策。两次检查之间有多条时只取最新，不支持原地换局。换事实即换结果队列，旧稿无法写入新队列。沿用两个后台工作位，满时当前快讯照发，空出后再接当前题。连接建立后等候回件没有生成倒计时，断连、服务报错或无效回件保留快讯，浏览不会重试。卡住的连接可能持续占位。这些运行参数及落位供试验评估。
