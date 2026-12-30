# Convoy · 舰队补给

联机时原版不派发单人读档事件。让时间跨月，`on_monthly_pulse` 为符合条件的玩家国家启动示例。下文的延迟从触发日算起。同一存档中已触发的国家不会每月重跑。

R30 不含 Convoy。可离线编译本例。游戏内演示需另配插件与支持舰队脚本的测试宿主，脚本没有 `convoy_resupply` 的同名退路。插件在入口通过 compile 声明下列固定文本，游戏数据库就绪后由宿主编译。舰队回调内 test 为真才执行 run。

| 作用域 | 种类 | 完整文本 |
|---|---|---|
| fleet | MIS_TRIGGER | convoy_eligible = yes |
| fleet | MIS_EFFECT | convoy_grant = yes |

在 VS 2022 x64 开发者命令提示符中，从仓库根执行。

~~~bat
if not exist out\examples mkdir out\examples
cl /nologo /std:c++20 /EHsc /utf-8 /O2 /LD /Icore\include examples\convoy\convoy.cpp /Foout\examples\convoy.obj /Feout\examples\convoy.dll /link /IMPLIB:out\examples\convoy.lib
~~~

按[登记说明](../../docs/L3.md#registration)配套安装 DLL 和 [词表](convoy.dll.words)，在测试 Mod 副本中请求该宿主分配的能力。只启用本例的 `mod` 子目录。使用至少有两支可移动舰队的测试档副本。

## 宿主接入

交付清单把 convoy.dll 绑定到无参数舰队动作 convoy_resupply。独立宿主发现插件后，在装载回调内接收上面两条声明。提供方必须在首次执行前准备好两条脚本，并提供同步舰队作用域、alive、compile、test 和 run。舰队引用只在本次同步回调有效，id 是临时借用号。核对存档时用游戏中的舰队编号。

## 验收

游戏首次加载该档时会在玩家国家选两支不同的可移动舰队。第一支挂 convoy_requested，连续调用两次。第二支只挂 convoy_control，调用一次。在 game.log 搜 CONVOY。应看到一次 grant、一次 delivered 和一次 withheld。另存后核对 fleet 中只有请求者拥有 convoy_supplied，且 convoy_deliveries 为 1。再按 ships 中的 fleet 编号找到所属舰船，只有请求方舰船的 timed_modifier 包含 30 天的 convoy_resupplied。国家旗标阻止重读示例自动再次选船。若舰队不足，对照不完整。

## 换规则

编辑 [条件](mod/common/scripted_triggers/convoy.txt) 和 [效果](mod/common/scripted_effects/convoy.txt)，保留两个名字和上表文本。例如在条件块中加一行 `is_ship_class = shipclass_military` 限制为军用舰队，或把效果中 days 改为 15。用未运行过本例的存档重新启动游戏。改了条件要同步调整测试事件的选船条件。要保持一次性，保留检查和写入 convoy_supplied 的两处脚本。换脚本名需同步改插件入口的声明。

自己的同步事件只需在 fleet 作用域中调用 `convoy_resupply = yes`。移除示例的读档入口和事件，自行设置请求旗标。插件只在当前回调内借用舰队，test 为真才 run。run 没有成功返回值。效果以游戏状态为准。界面和外部输入不得直接调用本词，玩家操作只经原生预声明的同步按钮。
