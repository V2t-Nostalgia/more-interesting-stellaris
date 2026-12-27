<!-- SPDX-License-Identifier: MIT -->
# 从源代码准备两份作者包

作者脚本随 Mod 装在 mis/main.lua。需要已分别核准两套声明的舰队宿主。下面的命令只整理样例，默认安装不含专用提供方。在仓库根按 [Lua 构建指南](../../README.md) 构建插件，以下 PowerShell 命令使用 plugins/lua/bin 中的产物。每次准备时选用新的目录。

~~~powershell
$p = "plugins/lua"
$out = "out/fleet-authors"
New-Item -ItemType Directory -Path "$out/examples/convoy", "$out/mis/plugins"
Copy-Item "$p/examples/fleet-packs/stage.py", "$p/LICENSE.txt", "$p/LUA-LICENSE.txt" $out
Copy-Item "$p/bin/mis_lua.dll" "$out/mis/plugins"
Copy-Item "$p/examples/academy" "$out/examples" -Recurse
Copy-Item "examples/convoy/mod/*" "$out/examples/convoy" -Recurse
Copy-Item "$p/examples/convoy/mis" "$out/examples/convoy" -Recurse
Set-Location $out
~~~

一次选择一个已核准的舰队包，可另启用已登记的普通内容包。下文步骤在输出目录执行。不要另套单包示例的 delivery.patch。

## 一份宿主，两个舰队 Mod

这个示例包需要已接入这两组授权的 ABI 1 单机宿主。包内有同一个 mis_lua.dll、两份普通 Mod、作者脚本与许可。默认五项宿主缺 read_file、alive、compile、test、run。还要有受权的舰队借用、同步分派、游戏脚本编译执行和启动时的已启用包选择。游戏、宿主与测试档不在包内。

## 各跑一次

1. 退出游戏。用 Python 3 在解压目录下运行下面两条命令。输出目录必须尚不存在，建议放在纯英文短路径。脚本只写新目录，不启动游戏。
2. 先取 supply 中的 mis/plugins/mis_lua.dll，放入独立游戏副本的同名目录。在已批准的交付配置中登记 supply/userdir/mod/convoy 全包，启动时由同一登记根提供 mis/main.lua。只装这一份 DLL，移除同名词的原生插件。使用脚本打印的绝对路径作为 -userdir 参数。不要移动生成的 userdir，描述符记录了绝对路径。
3. 在该隔离目录里读一份有至少两支可移动舰队、未运行样例的单人存档副本。事件自动执行。暂停、另存、退出。
4. 保留游戏副本、核心和 DLL。重新登记 school/userdir/mod/academy 并选用对应的授权声明，改用 school 对应的 -userdir 和同一份原始存档的新副本，重复步骤 3。首次运行的另存结果不能当作第二次的输入。

~~~text
python stage.py convoy supply
python stage.py academy school
~~~

| 启用项 | mis.log 注册 | game.log 结果 | 另存核对 |
|---|---|---|---|
| mod/convoy.mod | convoy_resupply | CONVOY 请求、发放、确认 1、拒发 | 请求方 convoy_deliveries=1，所属船各有 30 天修正。对照无补给。 |
| mod/academy.mod | academy_train | ACADEMY 报名、导航、编队、结业 2、旁观 | 学员 academy_lessons=2，有 academy_navigation、academy_graduate。旁观者无课时。 |

舰队由游戏随机选择。按 fleet 内请求、报名或对照标记区分角色。补给修正在 ships 中按 fleet 编号关联。每个样例都会设置国家旗标防止重跑。

## 修改 Lua

编辑 examples 下相应包的 mis/main.lua，重新装配到新目录、登记并冷启动。插件加载时通过 read_file 读取一次。下例保留训练判断，作者可在判断后加 and false 放弃发放。

~~~lua
return {
    action = "academy_train",
    trigger = "academy_can_train",
    effect = "academy_lesson",
    execute = function(fleet, rules)
        if fleet:test(rules.trigger) then
            fleet:run(rules.effect)
        end
    end
}
~~~

三个名称只能整体匹配本包授权。补给用 convoy_resupply、convoy_eligible、convoy_grant。训练用上表函数中的名称。只改 Lua 名称不能注册新词。资格和效果正文在 Mod 的 common/scripted_triggers 和 common/scripted_effects 下。令牌和舰队借用仅限本次同步回调。示例只用读档事件，不允许本地显示、外部消息或文件直接影响模拟，玩家输入只经原生预声明的同步按钮。

[交付者配置与登记步骤](delivery/README.md)

## 和普通内容包同时启用

一个舰队作者包可与其他已登记内容同时启用。以下复用训练包。把仓库 examples/hello/mod 整个目录原样复制到作者包 examples/hello，再将同一宿主构建的 hello.dll 放入作者包 mis/plugins。不要把 Hello 的文件并进 academy，也不要在插件旁放 Lua 文件。

在作者包根执行。目标必须是新目录，生成的描述符使用绝对路径。

    python -B stage.py academy D:/trial --hello first

按 delivery/README.md 登记这两个目录并部署一次。隔离单人宿主只安装 hello.dll 和 mis_lua.dll。固定核心、插件和交付描述。每次从同一份未运行过示例的测试档副本冷启动，分别将 userdir/dlc_load.json 的 enabled_mods 设置为以下数组。不要移动目录，也不要复用已经结业的结果档。

    ["mod/hello.mod", "mod/academy.mod"]
    ["mod/academy.mod", "mod/hello.mod"]
    ["mod/hello.mod"]

前两场各有 navigation、formation、graduate 和 observer。查看存档 fleet 段，学员有 academy_graduate 和 academy_lessons=2，旁观者无课次。第三场没有训练事件。三场游戏日志均须有 MIS Hello match yes、previous no、current yes、done，不能出现 MIS Hello shell。仅供单机测试。
