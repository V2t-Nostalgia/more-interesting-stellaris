<!-- SPDX-FileCopyrightText: 2026 more-interesting-stellaris contributors -->
<!-- SPDX-License-Identifier: MIT -->

# More Interesting Stellaris

[English](README.md) · **简体中文**

**More Interesting Stellaris（MIS）是一个通过原生插件扩展 PDXScript 的《群星》Mod 开发框架。** 插件可以注册新的效果和触发条件，Mod 作者可以在同一段脚本中调用原版指令和扩展指令。

Mod 在 `mis/requires.txt` 中声明依赖。游戏启动时，MIS 读取当前播放集中已启用作品的声明，加载对应的已安装插件。多个 Mod 可以共用同一插件。修改脚本和素材无需重新编译 MIS。

**游戏版本** · Windows x64 · 《群星》4.6.2（Steam 构建 27144646）

**开发阶段：Alpha**

MIS 仍在开发中。即使是经过测试的功能，在不同的 Mod 组合、存档或联机环境下也可能出现异常。提交问题前请参阅[排错与贡献](#排错与贡献)。

> [!WARNING]
> MIS 是非官方项目，与 Paradox Interactive 没有隶属关系，也未获得其背书。
> MIS 会在《群星》进程中加载原生运行库和插件。请仅安装来源可信的插件，并在使用前备份存档。

[功能与依赖](#功能与依赖) · [安装](#安装) · [示例模组](#示例模组) · [脚本开发](#脚本开发) · [插件开发](#插件开发) · [从源码构建](#从源码构建) · [兼容性](#兼容性)

## 功能与依赖

| 能力名 | 所属安装包 | 功能 |
| --- | --- | --- |
| `eventfilm` | `01-MIS` | 在[事件窗口](examples/eventfilm/README.md)内播放有声视频。[逐选项播放](dialogue/README.md)另需接入对话路由。 |
| `posttext` | `01-MIS` | 接收本地程序的回信，更新[已打开窗口中的文字](examples/posttext/README.md)。 |
| `music` | `01-MIS` | 按游戏歌单中的曲目名称切歌，或停止播放。 |
| `camera` | `01-MIS` | 以可见的行星、恒星、舰船或舰队为取景参照或拍摄目标，用[脚本控制镜头](plugins/cinematography/README.md)。 |
| `helm` | `02-Helm` | 为 Helm 提供舰船接管、驾驶、跨星系航行和控制权交还。 |
| `local-news` | `03-GalaxyInternet` | 在本机处理[国家事件](distribution/parts/03-GalaxyInternet/documents/mod/galaxyinternet/events/gi_news.txt)，通过 `posttext` 向对应玩家显示本国通报。 |

## 安装

从 [Releases 页面](https://github.com/V2t-Nostalgia/more-interesting-stellaris/releases) 下载 [Player.zip](https://github.com/V2t-Nostalgia/more-interesting-stellaris/releases/download/v0.1.0-alpha.1/Player.zip)。GitHub 自动生成的源码压缩包不含安装程序。自行制作玩家包请参阅[从源码构建](#从源码构建)。

1. 退出游戏和 Paradox 启动器。解压 `Player.zip`，运行 `MIS-Setup.exe`。
2. 核对游戏目录。如果游戏使用了 `-userdir`，请在安装器中填写相同的绝对路径。
3. 点击「安装或升级…」，先选择 `01-MIS`，再逐个选择需要的可选安装包。
4. 从 Steam 启动《群星》，在 Paradox 启动器中将已安装的 Mod 加入播放集并启用。

玩家无需编译或另装 Python。若缺少 Visual C++ 运行库，可运行包内 `Prerequisites` 下的 x64 安装程序。

退出游戏和启动器后再升级或卸载。再次选择同一游戏目录和用户目录。要移除单个项目，点击「卸载作品…」并选择该项目的解压目录。「卸载全部」按 `MIS.install` 清单处理已安装的包，并保留检测到已修改的文件。请保留该清单及安装器为原有 `d3d9.dll` 改名保存的文件，以便卸载时恢复。

## 示例模组

三个项目共四个可选 Mod，可以单独启用或加入同一播放集。旧版 Helm 的驾驶状态不会迁移。建议在新局中试用驾驶和开场镜头。

| 项目 | 安装包 | 操作与触发条件 |
| --- | --- | --- |
| Helm | `02-Helm` | 开场运镜结束后，选中一支己方空闲单舰舰队。解除暂停，按 **F8** 接管。**W** 前进或恢复速度，**A/D** 转向。航行中松开 **W** 后按 **S** 减速，再按 **F8** 交还控制权。 |
| GalaxyInternet | `03-GalaxyInternet` | 在首都行星的「决议」中选择「打开银河网」。修改首次接触政策后，重新打开新闻页查看本国通报。 |
| Movie Stellaris | `05-Transit` | 新开局后，解除暂停前进入首都星系。第 3 天，镜头转向恒星。 |
| Movie Stellaris | `04-Crossing` | 新局进入首都星系，保持星系视图，用右键给本国单舰舰队下达较远的系内移动命令。开局第 7 天，舰队须仍在首都星系内移动才能触发运镜。 |

Transit 和 Crossing 都是一次性开局事件，当前没有重播入口。

## 脚本开发

### 镜头示例

在 Mod 根目录的 `mis/requires.txt` 中声明镜头能力。

```text
camera
```

将下列代码放入玩家国家事件的选项中。执行该选项时，玩家须位于母星所在的星系视图。

```pdxscript
home_planet = {
    mis_camera_anchor = yes
    solar_system = { star = { mis_camera_target = yes } }
    mis_camera_shot = {
        anchor = saved
        target = saved
        distance = 220
        yaw = 1
        pitch = 0.45
        seconds = 3
    }
}
```

`mis_camera_anchor` 将母星设为取景参照，`mis_camera_target` 将该星系的恒星设为拍摄目标。`mis_camera_shot` 使用这两个对象执行一段 3 秒的镜头。脚本在事件执行时根据当前国家确定两个对象。

两套[演示工程](docs/AUTHOR-GUIDE.md#从工程导出两套分镜)仅用 Python 即可导出。[Movie Stellaris 创作工具](tools/cinematography/README.md)支持通过本地 MCP（Model Context Protocol）连接预览镜头，并将分镜导出为 PDXScript。播放导出的分镜需要镜头插件，玩家无需安装 MCP 客户端。

### 组合多个插件

[作品声明](docs/MOD_RESOURCES.md)每行填写一项能力。例如，同时使用影片和音乐的事件需要分别声明 `eventfilm` 和 `music`。在效果块中写入 `mis_play_song = "maintheme"` 可按歌单名称选曲，`mis_stop_music = yes` 可停止播放。

建议将事件条件、选项和游戏结果保留在事件脚本中，确保影片播放失败时玩家仍能作出选择。[最后一班引航船](examples/orbitpost/README.md)演示两个插件如何配合同一段剧情，[港湾快讯](examples/mailbox/README.md)演示如何与本地进程通信。

## 插件开发

[作者指南](docs/AUTHOR-GUIDE.md)与[示例清单](examples/README.md)列出了能力、所需文件和可运行的示例。 Hello、Beacon 及信箱示例属于开发材料，需要单独构建和安装。它们不随 `01-MIS` 启用。

原生插件通过 [C 接口](core/include/mis/mis.h)注册脚本名称、参数类型、适用作用域和回调函数。宿主将脚本调用分派给对应的插件。游戏适配模块负责接入受支持的《群星》版本。

- [SDK 构建与离线测试](docs/L3.md#build)
- [Hello 插件](examples/hello/hello.cpp)及[调用该插件的事件](examples/hello/mod/events/hello.txt)

## 从源码构建

[源码目录与组件对应关系](docs/SOURCE.md)

本仓库提供玩家包的全部 MIS 源码，包括 [Windows 游戏接入与驾驶](platform/windows/)、[宿主](core/)、[插件](plugins/)、安装器和[作品文件](distribution/)。构建使用随源码提供的 4.6.2 适配数据，不需要适配工具或游戏安装。

1. 按 [Windows 构建指南](docs/BUILD-WINDOWS.md)准备工具链，运行 `tools\build-windows.cmd`。产物位于 `out/bin/`。
2. 按[打包说明](docs/PACKAGE.md)准备 Python 嵌入式运行库和 Visual C++ 运行库安装程序，运行 `python -B tools/package_release.py`。
3. 在 `out/release/` 取得 `Player.zip` 和校验清单。使用 `python -B tools/package_release.py --check` 复核。

只开发插件可直接使用 SDK 的 CMake 构建。该构建与完整玩家包构建分开。

## 兼容性

- **作品格式**　使用已解压、描述符中带有 `path` 的 Mod。MIS 会跳过仅有 `archive` 的描述符。
- **插件安装**　新增原生插件需要更新安装目录的 `mis/plugins.json`。作品使用已安装的能力时，只需在依赖文件中声明能力名。
- **多人游戏**　所有玩家应使用相同的游戏版本、MIS 包、播放集和加载顺序。多人验证仍在进行。
- **镜头**　仅能拍摄当前星系中对本机玩家可见的对象。镜头指令不会自动切换星系或揭开战争迷雾。

## 排错与贡献

加载错误见游戏目录的 `mis.log`，脚本错误见《群星》用户目录的 `logs/error.log`。提交问题时，请注明游戏版本、MIS 发行标签或提交号、启用的 Mod、最小复现步骤、预期结果和实际表现。联机问题还需注明各玩家执行的操作及各自看到的结果。

## 许可

MIS 按文件分别采用 MPL-2.0 和 MIT。适用范围见 [LICENSE](LICENSE)，条款全文见 [LICENSES](LICENSES/)。
