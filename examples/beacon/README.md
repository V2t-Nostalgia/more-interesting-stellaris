<!-- SPDX-License-Identifier: MIT -->
# 行星信标 · 写一个动作和一个条件

联机时原版不派发单人读档事件。让时间跨月，`on_monthly_pulse` 为符合条件的玩家国家启动示例。下文的延迟从触发日算起。同一存档中已触发的国家不会每月重跑。

先把信标放在 A，检查 A 亮、B 暗，再移到 B，检查 A 暗、B 亮。四次判断都发生在同一个隐藏事件 orbit36.1 内。下一天的窗口只报告结果。

[beacon.c](beacon.c) 使用 ABI 1 默认五槽宿主中的三个函数。入口先核对版本、effect、trigger 和 scope，然后登记两个 planet 词。两者参数声明都是空串，脚本用 yes 调用。

|脚本|插件做什么|缺插件时的同名脚本|
|---|---|---|
|orbit_set_beacon = yes|在当前行星回调内开启信标|[动作](mod/common/scripted_effects/beacon.txt) 只写 BEACON fallback|
|orbit_has_beacon = yes|查询信标是否开启，位置由事件另查|[条件](mod/common/scripted_triggers/beacon.txt) 恒假|

**只示范同一同步事件内先写后查。** 这里的静态变量可能一直留在 DLL 中，不随事件自动清空，也不写入存档。每次事件必须重新写入。不要跨事件、跨档或重开后沿用它，不要保存 mis_call。行星号只在本次回调内有效。事件用 orbit36_beacon_here 标出当前位置，移动时清除旧标志，最后一次查询后清除新标志。单独调用条件只能查开关，判断位置必须同时查 has_planet_flag。

## 1. 用安装头编译

在空目录放入本例的 beacon.c 和 SDK 安装目录下的 include\mis\mis.h，保留 include\mis 两层目录。若按仓库根 README 构建，安装头在 out\install\include\mis\mis.h。打开 VS 2022 的 x64 Native Tools 命令提示符，切到该空目录运行以下命令。

~~~bat
cl /nologo /std:c17 /W4 /WX /O2 /MT /LD /Iinclude /sourceDependencies deps.json beacon.c /link /OUT:beacon.dll
dumpbin /imports /exports beacon.dll
~~~

应得到 beacon.dll，导出 mis_plugin。deps.json 中唯一的 MIS 头应为刚复制的 mis.h。无需链接 Hello 或宿主导入库。此示例独立编译，默认安装不会替你部署它。

## 2. 先为自己的测试选两颗星

[事件](mod/events/beacon.txt) 第 7–20 行遍历国家，要求同一国家同时拥有大小为 18 和 16 的两颗高山星。两个严格不等式筛出整数大小。原测试里该国是耶尔委治国，A 是耶尔，B 是安全港。玩家是地球联合国，只接收结果。星名和编号没有写进 DLL。

换档时，在工作副本把第一个 every_country 块整体换掉。下面假设一个玩家国家恰有一颗大小 20 和一颗大小 14 的高山星。把类别和大小换成自己拥有的两个互斥且各自唯一的目标。保留 planet 作用域和目标名，后面的四次条件判断无需改动。

~~~text
every_country = {
    limit = { is_ai = no }
    every_owned_planet = {
        limit = { is_planet_class = pc_alpine planet_size > 19 planet_size < 21 }
        planet = { save_event_target_as = orbit36_a log = "BEACON A [This.GetName]" }
    }
    every_owned_planet = {
        limit = { is_planet_class = pc_alpine planet_size > 13 planet_size < 15 }
        planet = { save_event_target_as = orbit36_b log = "BEACON B [This.GetName]" }
    }
}
~~~

这个替换片段只说明写法。脚本不会自动排除多次命中。先看 game.log 中 BEACON A 和 BEACON B 后的星名，各自应只出现一次且对应不同的预定行星。缺项、重复或选错时，先改筛选再测。把[简中本地化](mod/localisation/simp_chinese/beacon_l_simp_chinese.yml) 中 orbit36.arrived 和 orbit36.ack 的星名一起换掉，保留 UTF-8 BOM。窗口文案是预写的，不能用它确认实际目标。

## 3. 放置并启用

1. 用已有的兼容 MIS 测试环境和一份可丢弃的测试存档。编出 DLL 本身不会加载宿主。只运行自己构建或信任的插件。
2. 在启动器创建一个独立本地 Mod，例如 Orbital Beacon。把本例 [mod](mod/) 下的内容复制到这个 Mod 根目录，descriptor.mod、common、events 和 localisation 应在同一层。保留启动器在目录外创建的 .mod 登记文件，让它指向实际目录。启用此 Mod，检查没有同名词冲突。不要多套一层 mod。
3. 在宿主支持的独立测试实例中，将 beacon.dll 放在 mis/plugins/beacon.dll。无需 Hello。不要把 DLL 放到 Mod 目录。使用默认五槽和支持该示例的配置。
4. 启动新进程，读取测试档。[读档入口](mod/common/on_actions/beacon.txt) 触发隐藏事件。让游戏时间前进一天，再看原版窗口。新开游戏本身不等于触发了读档入口。

## 4. 判断结果并做缺插件对照

先查宿主 mis.log 中是否同时登记 orbit_set_beacon 和 orbit_has_beacon，再查游戏 logs/game.log 中当次 BEACON 记录。事件先后向 A、B 写入。以下顺序对应 A1、B1、A2、B2。

|配置|四次查询|动作退路次数|排队后下一天|
|---|---|---|---|
|已登记两词|yes / no / no / yes|0|orbit36.2，BEACON OPEN linked，选项“向安全港出发”|
|同一 Mod，缺 DLL|no / no / no / no|2|orbit36.3，BEACON OPEN lost，选项“暂缓启航”|

两条路径都有 BEACON QUEUED。第二次测试前退出进程，使用同一份初始存档和相同 Mod，只让该实例不加载 beacon.dll，再启动读档。若无其他插件，宿主日志应有 no active registrations。单看失败窗不足以断定插件缺失，还要核对两次 BEACON fallback、四次判断与目标日志。只登记一个词也不算成功。

临时标志只供该事件汇总，排队后立即移除。选项只关闭窗口，不改变舰队航线。示例采用 4.6 系列的原版事件和简中资源。换目标后的片段需要在自己的测试档复核。
