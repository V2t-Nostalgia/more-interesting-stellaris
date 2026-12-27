<!-- SPDX-License-Identifier: MIT -->
# 独立宿主上的两次补给实验

使用同一份 [Lua 插件](../../README.md) 和[舰队 Mod](../../../../examples/convoy/mod)，只改 mis/main.lua。单机，宿主需已接入文末列出的游戏服务。

切换两个包用[双包说明](../fleet-packs/README.md)。下述补丁只配置单包的固定补给词，宿主还需按 [Lua 指南](../../README.md) 提供已登记脚本。

1. 宿主维护者在独立源码副本根目录执行 `git apply plugins/lua/examples/convoy/delivery.patch`，再构建舰队宿主。把脚本提供方的发布者同步设为 mis_lua.dll。原生 convoy.dll 和 Lua 插件二选一。
2. 将[正常版](mis/main.lua)作为舰队 Mod 的 mis/main.lua，按作者说明登记并启用整个 Mod。插件目录只放 mis_lua.dll。载入至少有两支可移动舰队、尚未运行示例的单人存档，触发读档事件后另存。
3. 退出游戏。用[放弃版](decline/mis/main.lua)替换该 Mod 的 mis/main.lua，重新登记，保持 DLL 不变。从原始存档再跑一遍。示例用国家旗标防重，不能续用上一场输出。

| 观察位置 | 正常 | 放弃 |
|---|---|---|
| mis.log | 注册 convoy_resupply | 同左 |
| game.log 搜 CONVOY | requested、grant once、delivered（次数 1）、withheld 各一次 | 只有 requested 和 withheld |
| fleet 中带 convoy_requested 的舰队 | convoy_supplied 且 convoy_deliveries=1 | 两者都没有 |
| ships 中 fleet 指向请求方的舰船 | 每艘有一份 30 天 convoy_resupplied | 无修正 |
| fleet 中带 convoy_control 的对照及其舰船 | 不发放 | 不发放 |

游戏会随机选船，两场的编号可以不同。放弃场条件仍求值，首次没有发放，第二次资格仍然为真。对照的条件始终为假。

## 怎样写

~~~lua
-- SPDX-License-Identifier: MIT
return {
    action = "convoy_resupply",
    trigger = "convoy_eligible",
    effect = "convoy_grant",
    execute = function(fleet, rules)
        if fleet:test(rules.trigger) then
            fleet:run(rules.effect)
        end
    end
}
~~~

放弃版本只在条件后加 and false。不要把 false 放在 test 前面，否则短路后看不到游戏判断。fleet 是本次同步回调借用的对象。只有本次测试为真才可申请一次发放，函数正常结束后插件复查借用并提交。run 无成功回执，以游戏状态为准。

要换资格或发放内容，改 mod/common 下的 scripted_triggers 或 scripted_effects 正文，保留两个名字。保留已发放旗标的检查和写入才能防止重复发放。自己的同步舰队事件用 convoy_resupply = yes，替换演示读档入口。禁止从本地显示、文件或外部输入直接改变模拟，玩家操作仅经原生预声明同步按钮。

## 宿主依赖

默认五项缺 read_file、alive、compile、test、run。还需要受权的同步 fleet 分派、当前世界与对象借用、插件准入清单和游戏侧脚本提供方。清单把 mis_lua.dll 绑定到一个无参数 fleet 动作 convoy_resupply。该发布者的同一路由须有以下两个准确声明。

~~~c
{"fleet", MIS_TRIGGER, "convoy_eligible = yes"}
{"fleet", MIS_EFFECT,  "convoy_grant = yes"}
~~~

插件在加载时用 read_file 读取当前登记包的 mis/main.lua，缓存源码，无需 var 或 fire。不得在词执行期间重新读盘。没有舰队提供方的宿主即使链接了服务组也无法运行示例。本包不含游戏、宿主或测试档。
