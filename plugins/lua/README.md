<!-- SPDX-License-Identifier: MIT -->
# Lua 舰队动作与行星词

Windows x64，ABI 1，受控单机。先解压作者包，在 author 下执行 `python -B -u check.py bin`。看到 PASS Lua checks、PASS fleet checks 和 PASS snapshot checks 就通过了。负例会故意输出诊断。两个探针调用真实 DLL 和 Lua，提供受控的宿主函数，不代替游戏验证。

[补给与训练共用一份宿主的装配方法](examples/fleet-packs/README.md)

## Lua 跟随 Mod

只装一份受信任的 mis/plugins/mis_lua.dll。作者在普通 Mod 内维护唯一入口，插件目录、工作目录和其他包里的同名文件都不会被搜索。旧版 DLL 旁文件模式已移除，迁移时将原脚本放到 Mod 的 mis/main.lua。行星词和舰队动作使用同一布局。

~~~text
academy/
  descriptor.mod
  mis/main.lua
  mis/README.txt
  events/academy.txt
  common/on_actions/academy.txt
  common/scripted_triggers/academy.txt
  common/scripted_effects/academy.txt
~~~

作者只需修改 Mod。mis/README.txt 是示例说明，不是插件依赖。脚本用无 BOM 的 UTF-8 文本，1 至 65536 字节。切换包或改文件后，装配方重新审核、登记并重启。一次只启用一个登记包。插件只在入口读取一次，运行期始终执行该次缓存，不会热载。缺件时不登记，训练事件的同名普通 scripted effect 仅记 ACADEMY fallback。

### 装配方

按仓库 docs/MOD_RESOURCES.md，在仓库根目录从已核准的基础配置生成新配置。以下示例假设已将整个训练 Mod 放到 staging/academy，并已建好 output 目录。

~~~bat
python -B tools/register_mod.py base.json staging/academy output/profile.json
~~~

将输出作为该可执行文件的受信任配置部署，放在 Mod 之外。完整清单含 descriptor.mod 和 mis/main.lua。资源登记不能代替插件及脚本授权。宿主须检查唯一启用的描述符、实际来源和目录名一致，用 files::verify_mod 核对整包。在首次组装 ABI 表之前将该目录的 mis/main.lua 按清单再次核对实际字节，通过 files::prepare 发布只读快照。启用 files 并提供 read_file，不需要 list。不要等到世界就绪才发布。清单不符应在准入前拒绝。若已登记的包不含入口，不能回退到相邻文件。仅使用可信且运行期间只读的包和配置。


## 写一个舰队训练事件

从 [Academy](examples/academy) 复制整个目录。舰队先学导航，再练编队，结业后无法再上课。修改 [main.lua](examples/academy/mis/main.lua) 的三个名称和函数体。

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

|字段|在 Mod 中哪里使用|
|---|---|
|action|在[事件](examples/academy/events/academy.txt)的舰队作用域写 `academy_train = yes`，无参数。|
|trigger|在 [scripted_triggers](examples/academy/common/scripted_triggers/academy.txt) 定义报名且尚未结业的条件。|
|effect|在 [scripted_effects](examples/academy/common/scripted_effects/academy.txt) 定义一节课，计数和进度交给游戏保存。|
|execute|同步调用一次。可以跳过测试或放弃执行。|

三个名字必须不同，均用小写英文字母开头，后接小写字母、数字或下划线，最长 63 字节。只填名字，不填 `= yes` 或脚本文本。改剧情时同步修改事件及两个脚本文件。新建 Mod 还需 descriptor.mod 和事件入口。退出游戏再更换，一次只装一份，撤除时同时停用 Mod 和插件。仅更改 Lua 分支不会改变声明。

用至少两支可移动舰队、尚未启动示例的单机档。读档事件在一支报名舰队上连调三次，对旁观舰队调用一次。预期 game.log 中 ACADEMY 后依次为 enrolled、navigation、formation、graduate、observer。存档中仅学员有 academy_navigation、academy_graduate 和 academy_lessons=2。将第 7 行改为 `if fleet:test(rules.trigger) and false then`，重新登记 Mod 并用原档启动。日志只剩 enrolled 和 observer，两支都没有课时。

## 换成补给

[独立宿主接入和两场存档对照](examples/convoy/README.md)

[补给脚本](examples/convoy/mis/main.lua) 与仓库 examples/convoy/mod 配套。作者包已把它们合在 examples/convoy。不要同时装原生同名插件。请求者调用两次，仅第一次获得补给，未请求者调用一次，不能获得补给。检查 CONVOY grant、delivered 和 withheld 各一次，存档请求方 convoy_deliveries 为 1。

旧版仅返回函数的舰队脚本不能标明授权对象，本版拒绝登记。迁移时给原函数加上上述三个名字，将函数作为 execute 字段，把 rules.eligible 和 rules.grant 分别改为 rules.trigger 和 rules.effect。原行星样例保持原写法。

## 宿主授权

插件无内置玩法名。宿主维护者按实际插件文件名、发布者、同步动作和作用域选择一行，分别授权同一条路由上的条件和效果。更换玩法需更新宿主授权，静态清单的宿主需重新构建，Lua DLL 保持不变。不要直接将未审核的 Lua 声明当作授权。

|舰队 effect 名，空参数，种类 64|fleet MIS_TRIGGER 精确文本|fleet MIS_EFFECT 精确文本|
|---|---|---|
|academy_train|academy_can_train = yes|academy_lesson = yes|
|convoy_resupply|convoy_eligible = yes|convoy_grant = yes|

加载期插件需要 read_file、effect、scope、alive、compile、test、run。默认五项不支持。宿主须校验登记的动作名。插件按顺序用 compile 领取两个不同的非空句柄，任一失败就不登记。只在批准的同步舰队动作借用本次对象。test 为假也可能是宿主拒绝。最近一次 test 为真后最多请求一次 run，此后不能再 test。返回时没有脚本错误且借用仍有效才执行，无成功回执。每次使用独立 VM，只给当前对象和本次不透明令牌，不提供编号、运行期源码入口、行星消息或外部输入。只用可信 Mod。数据库更换后需重新装载。


## 用一个 Lua 文件定义两个行星词

行星样例仅用于受控的 Windows x64 单机。先在作者包目录运行下列命令（Python 3.11+）。

~~~bat
python -B check.py bin
~~~

独立的 ABI 1 调用程序通过 read_file 将两份脚本分别交给同一 DLL。每组都先发 dawn，再查询 dawn、dusk，还会覆盖为 dusk。预期 relay 为 1、0，watch 为 0、1。第三次只改 relay 的比较符，结果变成 0、1。随后会故意触发几种错误，行星组应有 PASS Lua checks。

## 写自己的故事

复制 [relay](examples/relay) 整个 Mod。改 [main.lua](examples/relay/mis/main.lua) 最后一行的两个名字，同时改 [事件](examples/relay/events/relay.txt) 和 common 下同名 scripted effect、scripted trigger。词名用小写英文字母开头，后面可有小写字母、数字和下划线，共 1 至 63 字节。两个词不能重名，也要避开其他 Mod。若只想改判断，保留所有词名，把第 7 行的 == 改为 ~= 即可。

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

1. 退出游戏。一次选一个行星样例，将包含 descriptor.mod、mis/main.lua、events 和 common 的目录作为普通 Mod 启用。
2. 按上文登记 Mod，确认宿主在插件登记时已发布该包快照。
3. 读入有玩家母星的单机存档。在 game.log 查 Lua relay 或 Lua watch。撤下 DLL 后，原版脚本会记 fallback，两次查询都为 no（假设未设置示例保留旗标）。撤下 Mod 和插件 DLL即可移除。
4. 登记前没有 mis_call。加载错误送标准错误和 Windows 调试输出，回调错误经宿主送 error.log。从作者包根目录用 cmd.exe 运行下例，探针从标准输入模拟一次快照。重定向前的最后三项是动作名、条件名、写入 dawn 后查 dawn 的预期值。该探针专测两个样例的比较约定，自定义业务需改 probe.c 的断言。Lua 自身语法和运行错误包含文件及行号，宿主签名或资源错误只保证文件名。

~~~bat
bin\probe.exe .\bin\mis_lua.dll relay_send relay_matches 1 < examples\relay\mis\main.lua
~~~

## 从源码构建

插件独立构建，使用已安装的 ABI 1 头，不链接核心。依赖 MSVC 2022 x64、Windows SDK、CMake 3.20+、Ninja 和 [Lua 5.4.9 官方源包](https://www.lua.org/ftp/lua-5.4.9.tar.gz)。核对[官方 SHA-256](https://www.lua.org/ftp/) 为 2335b6c582a52654f94612bf10d2f4672805d05329aa6568b1d8cd9e5c6fb8e6 后解压。Lua VM 与辅助 API 静态链接，保留 [Lua MIT 许可](LUA-LICENSE.txt) 和[本目录 MIT 许可](LICENSE.txt)。在本目录的开发者命令行中执行，按实际位置替换两个路径。

~~~bat
cmake -S . -B bin -G Ninja -DCMAKE_BUILD_TYPE=Release -DMIS_SDK=C:/sdk -DLUA_SRC=C:/deps/lua-5.4.9/src
cmake --build bin --parallel 1
python -B check.py bin
~~~
