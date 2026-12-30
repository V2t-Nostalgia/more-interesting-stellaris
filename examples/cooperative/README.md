# 星港互助会

R30 不含此插件。这里是同步接口练习，游戏内验证需另配支持下述扩展表的测试宿主。请按[登记说明](../../docs/L3.md#registration)核对实际能力和词表后再启用决议。

同一颗行星可以同时等候两次投票。发起、完成和取消都由同步脚本给出同一个发生号。它只用来配对，不表示先后次序。

```pdx
coop_ballot_instance = { id = 101 on_finished = { log = "COOP vote A" } }
coop_ballot_instance = { id = 202 on_finished = { log = "COOP vote B" } }
coop_count_instance = { id = 202 }
coop_count_instance = { id = 101 }
```

两次结果依次打印 B、A。把第一条计票换成 `coop_cancel_instance = { id = 202 }`，只打印 A。完成会消费对应的投票并执行一次 `on_finished`，取消只消费。可在开票时附加 `limit`，完成时才在目标上检查。重复计票、取消后的计票和未知号都没有后续效果。

- `id` 在块内只写一次。传入 1 到 18446744073709551615 的十进制数字。词表用 `id:string` 保留原文，插件按无符号 64 位整数完整读取。无效编号不会占用或消费旧投票。
- 同一世界、发布者与目标上的未完成投票必须用不同发生号。重复开同号会报 `COOP busy`，保留先开的一票。旧通知仍可能到达时不要复用已消费的号。换世界清空待办，示例不提供跨读档恢复。
- 两端使用同一次同步剧情给出的号。示例决议在一次执行内把两组投票都处理完，故可用固定的示范值。不要按本机时钟、对象地址、借用号、玩家或回调抵达顺序推断对应关系。
- 旧写法 `coop_ballot = { on_finished = { ... } }` 配 `coop_count = yes` 或 `coop_cancel = yes`，独占编号 0，可与带号投票并存。无号通知只处理旧槽。并行时开票和收尾都用带 `_instance` 的词。

## 构建和核对

用含 `arm_instance` 和 `take_instance` 的配套核心与平台。以 C++20 编译 [coop.cpp](coop.cpp)，包含目录为 `core/include`。将 `coop.dll` 和 [coop.dll.words](coop.dll.words) 一起部署。宿主扩展表过短时带号调用会记录诊断，不降级为无号投票。

[行星决议](mod/common/decisions/cooperative.txt) 通过预算检查后，按 B、A、C 各记一次。D 被单独取消，不应出现 `COOP WRONG cancelled D`。接下来仍会执行原有顺序取消、计票、拨款与考察。
