<!-- SPDX-License-Identifier: MIT -->
# Lua 行星词与同步舰队补给

单机作者包先运行 `python -B check.py bin`。用同一份 DLL 验证原有行星词和下列舰队动作。负例会故意打印报错，最终应见 PASS Lua checks 和 PASS fleet checks。

## 舰队补给

[独立宿主接入和两场存档对照](examples/convoy/README.md)

把 [main.lua](examples/convoy/main.lua) 与仓库 examples/convoy/mod 的内容放在同一个普通 Mod 根目录。作者包已将它们合在 examples/convoy 下。启用这一份 Mod，把选定的 main.lua 复制到 mis/plugins/mis_lua.dll 旁边。卸下同名词的原生插件。修改后重新复制并重启。

~~~lua
return function(fleet, rules)
    if fleet:test(rules.eligible) then
        fleet:run(rules.grant)
    end
end
~~~

只返回一个函数会选择固定的同步动作 convoy_resupply。普通事件在当前舰队内写 `convoy_resupply = yes`。加载时宿主须为本插件路由预声明 fleet / MIS_TRIGGER / `convoy_eligible = yes` 和 fleet / MIS_EFFECT / `convoy_grant = yes`。这两个名字的正文由 Mod 的 scripted_triggers 和 scripted_effects 决定。需要 ABI 1 的 effect、scope、alive、compile、test、run 和同步舰队分派。默认五槽不支持，缺依赖或声明不登记。加载期只领这两个句柄，数据库更新后重新装载。只用受检的隔离单机宿主。

条件取假也可能是提供方拒绝。只能在本次 test 为真后请求一次 run，不能再 test。Lua 函数正常返回且当前借用仍有效才执行请求，无成功回执。传错规则、伪造接收者、重复请求、超限或脚本错误均放弃。新 VM 仅得到当次舰队及两个不透明标记，不能读行星消息、编号、文件、外部消息或玩家输入，不能传源码。宿主须负责授权和同步调用来源。信任边界是已批准的 Mod 和宿主，不支持多人。

用至少两支可移动舰队的全新测试档。读档事件会对请求方连发两次，对未请求者发一次。检查 game.log 的 CONVOY grant、delivered、withheld 各一次，存档仅请求者 convoy_deliveries 为 1。将第 3 行改为 `if fleet:test(rules.eligible) and false then`，用原档重新运行。仍会测试，此时两支均不发放，日志保留 requested 与 withheld。撤除时同时停用该 Mod、DLL 和旁边的脚本。

独立测试程序 fleet_probe.exe 用安装头提供受控的调用期引用，检查领取、派发、重复和失效。它不执行游戏 PDXScript。构建步骤见下文，生成两个探针与一个 DLL。


## 用一个 Lua 文件定义两个行星词

行星样例仅用于受控的 Windows x64 单机。先在作者包目录运行下列命令（Python 3.11+）。

~~~bat
python -B check.py bin
~~~

它在临时目录把两份行星 main.lua 轮流放到同一份 DLL 旁，启动独立的 ABI 1 调用程序。每组都先发 dawn，再查询 dawn、dusk，还会覆盖为 dusk。预期 relay 为 1、0，watch 为 0、1。第三次只改 relay 的比较符，结果变成 0、1。随后会故意触发几种错误，行星组应有 PASS Lua checks。

## 写自己的故事

复制 [relay](examples/relay) 整个 Mod。改 [main.lua](examples/relay/main.lua) 最后一行的两个名字，同时改 [事件](examples/relay/events/relay.txt) 和 common 下同名 scripted effect、scripted trigger。词名用小写英文字母开头，后面可有小写字母、数字和下划线，共 1 至 63 字节。两个词不能重名，也要避开其他 Mod。若只想改判断，保留所有词名，把第 7 行的 == 改为 ~= 即可。

~~~lua
local function remember(kind, message)
    return kind .. "/" .. message
end
local function check(kind, message, last)
    return last ~= nil and last == (kind .. "/" .. message)
end
return "relay_send", remember, "relay_matches", check
~~~

在 planet 作用域使用。两个词的参数都是 message:string。

~~~text
relay_send = { message = dawn }
if = {
    limit = { relay_matches = { message = dawn } }
    log = "Lua relay dawn yes"
}
else = { log = "Lua relay dawn no" }
~~~

- 只做本地日志展示。动作返回一个非空短字符串，条件必须返回布尔值。消息和结果各限 255 字节，不能含 NUL。动作失败清空结果，条件失败返回假。首次动作前 last 为 nil。
- 结果是整个插件共用的最后一个值，跨行星可见，不写入存档。只在同一同步事件内先写再查，切档后也要先写。不要用它控制奖励、持久状态或多人逻辑。需要按对象存档的值应由游戏脚本管理。
- kind 只有字符串 planet。宿主每次先检查当前借用的种类和有效编号，Lua 拿不到编号、对象、指针或调用句柄。每次回调在新 VM 重跑加载时缓存的文本，因此闭包和全局变量不跨调用。适合低频剧情。
- 仅 Lua 语言本身，无标准库、文件、网络、时钟、随机、模块、动态加载、游戏写入或按钮接口。没有外部输入。不要用这版驱动模拟。源文件为无 BOM 的 UTF-8 文本，最多 64 KiB。单次 VM 分配上限 2 MiB，指令钩子每 50000 条中止。限制不等于进程隔离，只用可信内容。

## 装配和排错

1. 退出游戏。一次选一个行星样例，将包含 descriptor.mod、main.lua、events 和 common 的目录作为普通 Mod 启用。
2. 在已配置好的隔离宿主中，把 bin/mis_lua.dll 和该 Mod 的 main.lua 放在同一 mis/plugins 目录。当前基础 ABI 无 Mod 根目录发现，装配时需复制这一个文件，改后重新复制并重启。不要同时装两份 DLL。
3. 读入有玩家母星的单机存档。在 game.log 查 Lua relay 或 Lua watch。撤下 DLL 后，原版脚本会记 fallback，两次查询都为 no（假设未设置示例保留旗标）。撤下 Mod 和这两件插件文件即可移除。
4. 登记前没有 mis_call。加载错误送标准错误和 Windows 调试输出，回调错误经宿主送 error.log。可在自己的临时目录放 DLL 和改好的 main.lua，运行下面一行。最后三项是动作名、条件名、写入 dawn 后查 dawn 的预期值。该探针专测两个样例的比较约定，自定义业务需改 probe.c 的断言。Lua 自身语法和运行错误包含文件及行号，宿主签名或资源错误只保证文件名。

~~~bat
probe.exe .\mis_lua.dll relay_send relay_matches 1
~~~

## 从源码构建

插件独立构建，使用已安装的 ABI 1 头，不链接核心。依赖 MSVC 2022 x64、Windows SDK、CMake 3.20+、Ninja 和 [Lua 5.4.9 官方源包](https://www.lua.org/ftp/lua-5.4.9.tar.gz)。核对[官方 SHA-256](https://www.lua.org/ftp/) 为 2335b6c582a52654f94612bf10d2f4672805d05329aa6568b1d8cd9e5c6fb8e6 后解压。Lua VM 与辅助 API 静态链接，保留 [Lua MIT 许可](LUA-LICENSE.txt) 和[本目录 MIT 许可](LICENSE.txt)。在本目录的开发者命令行中执行，按实际位置替换两个路径。

~~~bat
cmake -S . -B bin -G Ninja -DCMAKE_BUILD_TYPE=Release -DMIS_SDK=C:/sdk -DLUA_SRC=C:/deps/lua-5.4.9/src
cmake --build bin --parallel 1
python -B check.py bin
~~~
