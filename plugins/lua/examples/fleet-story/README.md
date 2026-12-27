<!-- SPDX-License-Identifier: MIT -->
# 第一张星图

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

## 核准和启动

装配者先逐项检查 trial/userdir/mod 内两份完整内容和 pending.json。故事目录中 descriptor.mod 描述包，common/on_actions 绑定单人读档，events 选一支机动舰队，common/scripted_triggers 检查已指派且未制图，common/scripted_effects 写入星图和旗标并提供无奖励的后备动作，mis/main.lua 决定是否执行。审核通过后在自己控制的目录独立写 approved.json。以本例为准，精确核对以下七项，拒绝其他发布者、入口、额外字段和未批准的词。普通 Hello 不能占用 Lua 入口。冻结审核过的文件，变更后重新审核登记。

~~~json
{"folder":"starwake","publisher":"mis_lua.dll","entry":"mis/main.lua","scope":"fleet","action":"starwake_survey","trigger":"starwake_can_chart","effect":"starwake_chart"}
~~~

在同一 PowerShell 中，令 $trusted 指向装配者持有 base.json 与 approved.json 的绝对目录，使用全新的 out.json 路径。base.json 是对应游戏的可信 format 1 基础配置。装配工具按传入声明登记，不代替审核。

~~~powershell
$mods = (Resolve-Path trial/userdir/mod).Path
$pack = "$repo/plugins/lua/examples/fleet-packs"
python -B "$pack/delivery/assemble.py" "$repo/tools/register_mod.py" "$trusted/base.json" "$trusted/approved.json" "$mods/starwake" "$trusted/out.json" --content "$mods/hello"
(Resolve-Path trial/userdir).Path
~~~

按 [舰队包说明](../fleet-packs/README.md) 准备支持舰队分派、多包登记的 ABI 1 单机宿主与 mis_lua.dll、hello.dll。默认宿主缺这些能力。由装配者安装 out.json 为对应游戏的可信配置，保持单机保护，用上面打印的绝对路径作为 -userdir，勿移动目录。换机器须在目标路径重新生成并核对两包字节。用有机动舰队和殖民地、没有本例标记的单人存档副本启动，读档后暂停并另存。

在 mis.log 查 starwake_survey、mis_hello、mis_is_hello。在 logs/game.log 查 starwake assigned、charted、confirmed 各一次，无 fallback，并核对 MIS Hello 的 match yes、previous no、current yes、done。用 ZIP 工具打开另存的 .sav，查看 gamestate 的 fleet 段。同一舰队应有 starwake_assigned、starwake_charted 和 starwake_charts=1。国家旗标 starwake_started 防止再次读档重跑。改 Lua 后用初始档的新副本冷启动。
