<!-- SPDX-License-Identifier: MIT -->
# 复核两位作者的不同决定

按 [投稿与装配](SUBMIT.md) 审核并发布两份故事。每包的条件都是已指派且尚未制图。条件通过只说明可以制图，是否调用效果由该作者的 execute 决定。两包各自有名为 mis/main.lua 的入口，使用不同的动作和脚本名。

晴礁的回调在条件通过时请求一次制图。

~~~lua
if fleet:test(rules.trigger) then
    fleet:run(rules.effect)
end
~~~

雾岸先取同一类条件的结果，再按作者预写的常量决定暂缓。本例的停航表示没有请求制图，不改变舰队移动命令。

~~~lua
local visible = fleet:test(rules.trigger)
local fog = true
if visible and not fog then
    fleet:run(rules.effect)
end
~~~

## 在单机里做对照

使用已接入多发布者的宿主。固定双包发布输出、两份插件和同一个未触发过故事的起档。先用 user-both 冷启动，另存并退出。保留宿主及两份 DLL，第二次换成只有雾岸的 user-mist，用起档的新副本。两次分别保存各自的 game.log 和普通压缩存档，勿混用不同场次的文件。

在本目录运行以下命令，替换为实际路径。

~~~powershell
python -B check_story.py D:/both/game.log D:/both/result.sav --expect sunreef chart --expect fogbank hold
python -B check_story.py D:/mist/game.log D:/mist/result.sav --expect sunreef absent --expect fogbank hold
~~~

| 预期 | 游戏原生日志 | 存档 fleet 段 |
|---|---|---|
| chart | assigned、charted、confirmed 各一次 | 同一舰队有本包 assigned 和 charted，charts 为 1 |
| hold | 只有 assigned | 本包只有指派，无制图标记或计数 |
| absent | 没有本包记录 | 没有本包指派、制图标记或计数 |

检查器只读这类模板生成的事件日志和含文本 gamestate 的压缩档。每个包独立核对，允许两家选中同一舰队。出现 fallback、重复制图或归属错误均应检查。hold 只证明已指派且无制图。要确认是作者主动放弃，还须从宿主分派记录核对同一包、舰队、条件返回真、没有对应的效果调用，并排除脚本错误。只在启动前审核和装配，不在运行中更换脚本或引入外部输入。
