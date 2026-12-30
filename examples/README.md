<!-- SPDX-License-Identifier: MIT -->
# 作者示例 · Stellaris 4.6.2

从仓库根运行教程命令，在 `out/` 建工作副本。示例目录不会作为玩家作品打包。普通作品在官方播放集启用解包目录，按[运行声明](../docs/MOD_RESOURCES.md)请求能力。不要把编译出来的 DLL 或供稿脚本放进 Mod。

## 使用 R30 的 01-MIS

| 示例 | 作品根与声明 | 还要准备什么 |
|---|---|---|
| [海湾来讯](eventfilm/README.md)与[第二家影片](eventfilm/TWO_MODS.md) | `eventfilm/mod` 和 `eventfilm/beacon` 各请求 `eventfilm` | 各自的带音轨片源，生成影片和 DDS。第二家与 Beacon 插件练习无关。 |
| [晨港值报](dawnwatch/README.md) | `dawnwatch/dawnwatch` 请求 `posttext` | 单独运行供稿程序。没有回包时使用初始文案。 |
| [给现有窗口供稿](posttext/README.md) | `posttext/sample` 含 `posttext` 声明和脚本片段 | 需已有的事件和控件。合入作品，单独启动匹配的供稿程序。 |

另见[分镜脚本](../plugins/cinematography/README.md)。只用随包 `camera` 拍摄时无需 MCP 服务。

## 离线练习与另配插件

以下练习需要额外的原生插件、配套宿主或离线测试环境。不要把目录名或 DLL 名当作能力名。使用另配宿主时，按[插件手册](../docs/L3.md#registration)核对其真实索引、词表和所需服务。脚本退路只在作品确实提供它时可用。

| 示例 | 核对范围 |
|---|---|
| [外交窗对话](orbits/README.md) | 可用本机界面和遮罩、Pillow、NumPy 离线生成。作品请求 `eventfilm`，逐选项切片另需支持[对话路由](../dialogue/README.md)的宿主。 |
| [Hello](hello/hello.cpp)、[Beacon](beacon/README.md) | [离线 ABI 测试和编译](../docs/L3.md#build)。游戏内原生分支另需相应插件。 |
| [港口来信](harbor/README.md)、[最后一班引航船](orbitpost/README.md) | 前者共用 Hello，后者组合 Hello 和 Beacon。未接入时可检查脚本退路。 |
| [图文信箱](mailbox/README.md)、[第一封信](mailbox/first_letter/README.md)、[具名信件](mailbox/AUTHOR.md) | 可离线生成作品。动态版另需 notice 和配套页面、文字与画面服务。 |
| [Convoy](convoy/README.md)、[星港互助会](cooperative/README.md)、[Folio](folio/)、[Frost](frost/)、[Relay](relay/)、[Wetlands](wetlands/) | 同步插件源码与脚本配套使用，需匹配的扩展服务。请勿单独启用脚本。 |
| [Traversal](traversal/) | 脚本遍历的源码检查，依赖核心实现。 |
| [驾驶练习](helm/README.md)、[观察](helm_look/README.md)、[驾驶与拍摄](helm_movie/README.md)、[面板](helm_deck/README.md) | 独立测试或旧版接入练习。玩家驾驶使用 `01-MIS` 和 `02-Helm` 随附的完整作品，勿混装训练脚本。 |
