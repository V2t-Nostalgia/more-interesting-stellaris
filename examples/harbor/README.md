<!-- SPDX-License-Identifier: MIT -->
# 港口来信 · 两位作者共用一套行星词

R30 不含 Hello。公共包和故事可走原版备用剧情。原生分支和下表历史记录依赖另配的测试宿主。

联机时原版不派发单人读档事件。让时间跨月，`on_monthly_pulse` 为符合条件的玩家国家启动示例。下文的延迟从触发日算起。同一存档中已触发的国家不会每月重跑。

《退潮时分》的采集队想知道旧栈桥能不能走。《夜航归港》的船长等着灯塔亮起。两位作者各发一篇故事，都只依赖 **Harbor Letters**。玩家自己选篇目。公共包提供两个同名脚本退路，想让插件在事件内比对暗号，再装一份 [Hello](../hello/hello.cpp)。

## 玩家先选一行

从左到右显式勾选表中每个 Mod。letters 是 Harbor Letters，dawn 是 Dawn Watch，dusk 是 Dusk Watch。每行均在 Windows 版 4.6.2（Steam 27144646）单机冷启动两次，宿主一直保留。

|组合|启用顺序|hello.dll|次日《退潮时分》|触发两天后《夜航归港》|
|---|---|---|---|---|
|both|letters → dawn → dusk|一份|读出「潮水已退」，采集队走旧栈桥|核对「灯塔已亮」，船穿过防波堤|
|dawn|letters → dawn|一份|走旧栈桥|无夜篇|
|dusk|letters → dusk|一份|无晨篇|穿过防波堤|
|missing|letters → dawn → dusk|无|终端没有回音，用测深绳沿浅滩绕行|点起桅灯，请拖船带路|

**想少玩一篇就撤下那篇故事，想看两篇的备用剧情就保留三包、移走 DLL。** 单篇对照中另一篇没有部署。四组都保留公共包。没有测试缺公共包、无宿主、联机、热插拔或启动器自动补依赖。

### 装起来

1. 需要原生分支时，按[离线指南](../../docs/L3.md#build)编译 Hello。由配套测试宿主按[登记步骤](../../docs/L3.md#registration)安装一次 `hello.dll` 和 [词表](../hello/hello.dll.words)，在公共包工作副本中声明该宿主提供的能力。不要同时启用完整 Hello 示例 Mod 或《最后一班引航船》，它们也定义同名脚本。
2. 在自己的本地 Mod 开发环境创建独立目录。将 [letters](mods/letters/descriptor.mod)、[dawn](mods/dawn/descriptor.mod)、[dusk](mods/dusk/descriptor.mod) 中所选目录的内容分别原样放进 `mod/letters/`、`mod/dawn/`、`mod/dusk/`。每个目录内的 descriptor.mod 与 common 同层。不要把三份 common 合并，也不要把整个 mods 当作一个包。
3. 外层 `mod/letters.mod`、`mod/dawn.mod`、`mod/dusk.mod` 各沿用对应 descriptor.mod 的名字、版本和依赖，再加一行指向自己目录的 path。下面用本地相对路径示范晨篇。夜篇换成 Dusk Watch 和 `mod/dusk`。公共包用 Harbor Letters 和 `mod/letters`，去掉 dependencies。实测外层使用各自目录的绝对路径。

~~~pdx
name="Dawn Watch"
supported_version="4.6.*"
dependencies={ "Harbor Letters" }
path="mod/dawn"
~~~

4. 在启动器新建播放集，按表显式启用公共包和选中的故事。故事声明依赖方便辨认，仍要自己核对清单。每换一行都退出游戏，重新启动，读同一份玩家拥有母星的存档。推进一天看晨篇，点「沿岸出发」后如有暂停再继续。夜篇在触发两天后出现，只有夜篇也要等满两天。读档会重新触发，建议用事件尚未排队的存档比较。

## 两位作者各自交什么

|包|读档入口|事件与译文|
|---|---|---|
|Harbor Letters|无|只有[动作](mods/letters/common/scripted_effects/letters.txt)和[条件](mods/letters/common/scripted_triggers/letters.txt)两份脚本，另附描述符|
|Dawn Watch|[watchdawn.1](mods/dawn/common/on_actions/dawn.txt)|[晨篇事件](mods/dawn/events/dawn.txt) · [晨篇简中](mods/dawn/localisation/simp_chinese/dawn_l_simp_chinese.yml)|
|Dusk Watch|[watchdusk.1](mods/dusk/common/on_actions/dusk.txt)|[夜篇事件](mods/dusk/events/dusk.txt) · [夜篇简中](mods/dusk/localisation/simp_chinese/dusk_l_simp_chinese.yml)|

两篇各自登记读档和月度入口。第 8–10 行筛选有母星的玩家国家，再进入 `home_planet`。两个词都要在行星上调用。两篇实测用同一颗地球，下面的行号对两份事件都适用。

|事件行|晨篇|夜篇|
|---|---|---|
|12，mis_hello 写入|潮水已退|灯塔已亮|
|14，mis_is_hello 试错话，应为假|灯塔已亮|潮水已退|
|18，查自己的原话|潮水已退|灯塔已亮|
|19–20，原话命中|回 owner 排 watchdawn.2，等一天|回 owner 排 watchdusk.2，等两天|
|23–24，两次都假|排 watchdawn.3，等一天|排 watchdusk.3，等两天|

**先写后查要在自己的同一次事件里完成。** Hello 只记最后一句消息，所有行星和作者共用这一条。晨篇若今天写完、明天才查，夜篇可能已经覆盖了它。写和查之间也不要调用可能改写留言的事件。这里当场选好 .2 或 .3，延迟的只有开窗，窗口从本篇译文取字。错话用于检查串话，故事不引用对方的事件、文件或译文。结论只覆盖表中启用顺序。

### 再写一篇《午港》

复制晨篇目录为 `mod/noon`，只改新包。内外描述符改名 Noon Watch，外层 `mod/noon.mod` 指向新目录，保留 `dependencies={ "Harbor Letters" }`。把两个 dawn.txt 和译文文件的 dawn 改为 noon，文件内统一改用 watchnoon 命名空间、事件号前缀和译文键，更新日志标签与剧情。保持简中原编码。只交描述符、读档入口、事件和译文。**不要复制公共包的 scripted_effects 或 scripted_triggers，也无需向公共包登记篇名。**

例如在新事件的 home_planet 内替换原来写入和判断的整段，保留本篇两个 country_event，并给它们换上新译文。下面是改写练习，未计入八场。

~~~pdx
mis_hello = { message = "午钟三响" }
if = {
    limit = { mis_is_hello = { message = "午钟一响" } }
    log = "WATCH noon WRONG"
}
else_if = {
    limit = { mis_is_hello = { message = "午钟三响" } }
    owner = { country_event = { id = watchnoon.2 days = 3 } }
}
else = {
    owner = { country_event = { id = watchnoon.3 days = 3 } }
}
~~~

选自己可控、非空、无空格的短口令。公共动作把 `$message$` 传给同名条件，条件查 `mis_hello_$message$` 行星旗标。这里从不设置它，未命中时动作只记录 `MIS Hello shell`。不要让别的脚本设置这种旗标，也不要把任意玩家输入拼进旗标。先单独启用公共包和新篇，分别有、无 DLL 检查两条剧情，再加别篇。

### 按日志定位

- 接入 Hello 时在 `mis.log` 确认相应能力已提交，核对词表中的 `mis_hello`、`mis_is_hello`。在 `logs/game.log` 按篇名找 `WATCH dawn matched` 或 `WATCH dusk matched`，再看第 37 行的 `WATCH OPEN`。单篇场只应出现选中那篇。
- 未请求任何能力时 R30 可记录 `no capabilities requested`。两篇第 12 行各触发公共动作第 5 行一次，合计两条 `MIS Hello shell`。各篇随后是 `manual` 和第 46 行的 `WATCH OPEN`。双篇点晨窗还可看到 `WATCH ACK dawn`。
- 出现 `WRONG` 说明错话意外命中，该篇不会排窗。第 27 行的 `QUEUED` 在判断外，单看它不能证明已排窗。先检查重复定义和旗标。完全没有该篇记录时，先核启用清单、外层路径、读档入口和母星。
