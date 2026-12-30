<!-- SPDX-License-Identifier: MIT -->
# 最后一班引航船

联机时原版不派发单人读档事件。让时间跨月，`on_monthly_pulse` 为符合条件的玩家国家启动示例。下文的延迟从触发日算起。同一存档中已触发的国家不会每月重跑。

耶尔的引航灯转交给了安全港。值班员在原星输入「平安抵达」，终端却拒绝了。灯已经走了，那句「等我回家」还在吗？

[完整事件](mod/events/post.txt) 用两位作者已有的四个词写出这个故事。Hello 记一句话，Beacon 记一盏灯。**只在 A 留言，到 B 只移灯。** 有这两个插件后，编排新剧情只需写 PDXScript，无需改 C 或 C++。

## 先看四个词怎样接起来

下面是从完整事件抽出的最小写法。假设已在同一事件里保存两颗不同的行星为 post37_a 和 post37_b。照原样跑教程时不必把片段再粘贴一遍。

~~~text
event_target:post37_a = {
    orbit_set_beacon = yes
    set_planet_flag = post37_light
    set_planet_flag = post37_mail
    mis_hello = { message = "等我回家" }
}
event_target:post37_a = { remove_planet_flag = post37_light }
event_target:post37_b = {
    orbit_set_beacon = yes
    set_planet_flag = post37_light
}
event_target:post37_a = {
    if = {
        limit = {
            has_planet_flag = post37_mail
            mis_is_hello = { message = "等我回家" }
            NOT = { AND = { has_planet_flag = post37_light orbit_has_beacon = yes } }
        }
        log = "原星有信，灯已熄灭"
    }
}
# 完成所有查询后再清理
event_target:post37_a = { remove_planet_flag = post37_mail }
event_target:post37_b = { remove_planet_flag = post37_light }
~~~

四个词都要求 planet 作用域。进入 event_target 块，就在那颗行星上写或查。最后一个 limit 要求两项同时成立。要证明灯到了 B，还要像原事件那样进入 B，确认灯亮且 B 没有收信旗标。

- [Hello](../hello/hello.cpp) 的 mis_hello 保存最近一句非空 message。mis_is_hello 比较完整字符串，事件用 post37_mail 定位收信行星。先故意查「平安抵达」，再查原话。查错不会清除留言。在 B 再写一句会覆盖 A 的记录。
- [Beacon](../beacon/beacon.c) 的 orbit_set_beacon 开启信标，orbit_has_beacon 查询开关。事件移动 post37_light，并在最后一次检查后清除两个行星旗标。两词都不带参数，用 yes 调用。移灯不会改动 Hello 的记录。

在每次隐藏事件 post37.1 内先写后查。两个 DLL 各自只记最后一次写入，不能当作每颗星一份的信箱，也不要依赖跨事件或跨档的旧值。事件把判断结果汇总给玩家国家，选定明天要显示的事件后立即清掉临时标志。第二天不再查询插件。

## 从干净仓库构建已有插件

有可信的配套 DLL 可直接进入下一步。从源码构建时，打开 VS 2022 x64 Native Tools 命令提示符，切到仓库根目录。按[构建说明](../../README.md)准备 Windows SDK、CMake、Ninja 和 nlohmann/json 3.12.0。将 JSON_ROOT 改成直接包含 nlohmann\json.hpp 的目录。

~~~bat
set "JSON_ROOT=C:\deps\json-3.12.0\include"
cmake -S . -B out/default -G Ninja -DCMAKE_BUILD_TYPE=Release "-DJSON_INCLUDE=%JSON_ROOT%"
cmake --build out/default --parallel 1
cmake --install out/default --prefix out/install
cl /nologo /std:c17 /W4 /WX /O2 /MT /LD /Iout\install\include examples\beacon\beacon.c /Foout\beacon.obj /Feout\beacon.dll /link /IMPLIB:out\beacon.lib
~~~

默认安装得到 out\install\mis\plugins\hello.dll。最后一行用安装头另编出 out\beacon.dll。两个文件各导出 mis_plugin。编译成功只说明得到了插件，运行还需要已配好兼容版本的 MIS 默认五槽宿主。

## 两个插件，一份普通 Mod

1. 在独立的测试环境中，将要测试的 DLL 放在宿主的 mis/plugins/，保留 hello.dll 和 beacon.dll 原名。只加载自己编译或信任的文件。
2. 用启动器创建本地 Mod，例如 orbitpost。把[六件文件](mod/)复制到它的根目录。让 descriptor.mod 和 common、events、localisation 在同一层，保留启动器在目录外生成的 .mod 登记文件。启用 The Last Lighthouse。**不要再启用 Hello 或 Beacon 自己的示例 Mod**，本故事已包含四个同名脚本退路和自己的读档入口。
3. 先确认选星条件适合自己的测试档。原事件第 7–20 行遍历国家，要求同一国家拥有大小 18 和 16 的高山星各一颗。实测 A 为耶尔，B 为安全港，两颗星同属耶尔委治国，玩家地球联合国只收窗口。筛选不会自动保证唯一。若没有这样的组合，请先按下一节换目标。
4. 启动新进程，读一份测试存档，使用简中并让时间前进一天。[读档入口](mod/common/on_actions/post.txt) 触发隐藏事件。对照其他组合时退出进程再换 DLL，保持同一份 Mod 与同一初始存档。无需运行时卸载插件。

### 换成自己的两颗星

例如玩家恰有一颗大小 20 和一颗大小 14 的高山星，可用下面这段替换第 7–20 行的第一个 every_country 块。按自己的星球修改类别和两个大小区间。保留 planet 作用域、目标名与后面向玩家发窗的第二个 every_country 块。

~~~text
every_country = {
    limit = { is_ai = no }
    every_owned_planet = {
        limit = { is_planet_class = pc_alpine planet_size > 19 planet_size < 21 }
        planet = { save_event_target_as = post37_a log = "POST A [This.GetName]" }
    }
    every_owned_planet = {
        limit = { is_planet_class = pc_alpine planet_size > 13 planet_size < 15 }
        planet = { save_event_target_as = post37_b log = "POST B [This.GetName]" }
    }
}
~~~

先确认日志中 POST A 和 POST B 各选到唯一且不同的预定行星。换星名或留言时同步改[简中译文](mod/localisation/simp_chinese/post_l_simp_chinese.yml)，保留 UTF-8 BOM。若改留言，请一起改写入和两次原话查询，保留一句不同的错误口令。换目标片段是移植示例，下面记录对应仓库里的原脚本。

## 三种实装分别看到什么

窗口标题都是「最后一班引航船」，按钮都是「记入航海日志」。正文由脚本选择预写译文。下表中四个灯值依次是移交前的 A、B 和移交后的 A、B。

|放进 mis/plugins 的示例 DLL|灯值|玩家读到的故事|次日事件和 game.log|
|---|---|---|---|
|Hello 和 Beacon|亮、暗、暗、亮|耶尔拒绝「平安抵达」，仍认得「等我回家」。安全港亮灯，收件箱为空。|post37.2 · POST OPEN both|
|只有 Hello|暗、暗、暗、暗|信还在耶尔，安全港没收到。两地都没亮灯，引航船留在原地等候。|post37.3 · POST OPEN hello|
|只有 Beacon|亮、暗、暗、亮|灯从耶尔转到安全港。两地都查不到原话，耶尔也不认错误口令。|post37.4 · POST OPEN beacon|

第 54 行先检查 B 起初没灯、A 后来没灯、错误口令被拒和 B 无信。若这些前提都满足，A 起初亮且 B 后来亮时，A 有信选 .2，无信选 .4。两次都没亮且 A 有信选 .3。其余状态进入 post37.5「值班记录无法确认。暂缓启航。」这是保底分支，不在上述三组验证中。

## 缺插件时为何还能继续

[脚本动作](mod/common/scripted_effects/post.txt)和[脚本条件](mod/common/scripted_triggers/post.txt)都放在这个 Mod 里。词名和参数要与 DLL 声明一致。

- 缺 Beacon 时，orbit_set_beacon 只记 BEACON fallback，orbit_has_beacon 恒假。第 22、30 行各走一次退路。Hello 仍会留下信。
- 缺 Hello 时，mis_hello 仍接收 message，用 mis_is_hello = { message = $message$ } 转交实参。条件查询行星旗标 mis_hello_$message$，本故事从不设置它。第 23 行因此记一次 MIS Hello shell。不要删掉占位符或让别的脚本设置同名旗标。Beacon 仍能移灯。

## 没看到预期结果时

1. 先看宿主 mis.log。Hello 应有 mis_hello 和 mis_is_hello，Beacon 应有 orbit_set_beacon 和 orbit_has_beacon。少一个词就先检查插件目录、宿主版本与登记日志。两者齐全时不应出现上述退路日志。
2. 在游戏 logs/game.log 搜 POST。没有 A、B 星名时检查是否真正读档、只启用了这一份 Mod，以及目标是否存在。名字重复或选错时先修选择器。日志星名比窗口的固定译文更适合确认目标。
3. 顺序查 A1、B1、A2、wrong、A 的信、B 的信、B2。三组均应有 POST wrong no 与 POST B no letter。只有 Beacon 时是 POST A no letter alone，另两组是 POST A letter without light。若不符，核对 event_target、message 和两个脚本退路文件，再查 logs/error.log。
4. 已有 POST QUEUED 却没有 POST OPEN 时，让时间前进一天，核对玩家国家有母星。已开窗但字句不符，检查当前语言与译文键。窗口本身不能证明某个 DLL 已加载。

以上三组各在 4.6.2 单机验证两次，使用同一份六文件 Mod。未覆盖多个 Mod 并存、多人或跨档状态。
