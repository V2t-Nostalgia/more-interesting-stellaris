<!-- SPDX-License-Identifier: MIT -->
# 第一张星图

联机时原版不派发单人读档事件。让时间跨月，`on_monthly_pulse` 为符合条件的玩家国家启动示例。下文的延迟从触发日算起。同一存档中已触发的国家不会每月重跑。

两位作者独立投稿、审核与组合装配见 [双人投稿指南](SUBMIT.md)。下文保留单故事与 Hello 联用的流程。

在仓库根打开 PowerShell，使用 Python 3.10 或更新版本。作者只需一个 Lua 回调文件。下面会在空目录创建名为 starwake 的故事，连同 Hello 一起装入新的隔离 userdir。生成时不用 DLL，也不会执行 Lua 或批准声明。

~~~powershell
$repo = (Get-Location).Path
$demo = "$repo/plugins/lua/examples/fleet-story"
New-Item -ItemType Directory first-story -ErrorAction Stop
Set-Location first-story
Copy-Item "$demo/survey.lua" starwake.lua
python -B "$demo/story.py" starwake.lua trial
Get-Content trial/pending.json
Get-ChildItem trial/userdir/mod/starwake -File -Recurse
~~~

换故事名只改输入文件名。用 3 至 32 位小写英文字母、数字或下划线，以字母开头，避开 hello、设备名和其他已启用的命名空间。文件是 UTF-8 的函数体，可直接编辑。比如把最后的调用换成 return 就会放弃制图。每次生成用新的输出路径。Lua 语法和声明由宿主加载时检查，包装后最多 64 KiB。只在同步事件借用本次 fleet 和 rules，通过 test 才可请求 run。不要保存句柄或引入本地输入。

## 启动

用已有舰队与 Lua 功能的宿主，按[装配说明](../fleet-packs/delivery/README.md)提供插件及运行时声明。通过播放集启用故事和配套内容。

在 mis.log 查 starwake_survey、mis_hello、mis_is_hello。在 logs/game.log 查 starwake assigned、charted、confirmed 各一次，无 fallback，并核对 MIS Hello 的 match yes、previous no、current yes、done。用 ZIP 工具打开另存的 .sav，查看 gamestate 的 fleet 段。同一舰队应有 starwake_assigned、starwake_charted 和 starwake_charts=1。国家旗标 starwake_started 防止再次读档重跑。改 Lua 后用初始档的新副本冷启动。
