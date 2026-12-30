<!-- SPDX-License-Identifier: MIT -->
# Mod author guide · Mod 作者指南

[English](../README.md#scripting) · [简体中文](../README.zh-CN.md#脚本开发) · [示例与依赖](../examples/README.md) · [原生插件 SDK](L3.md)

## 在现有 Mod 中使用 MIS

在描述符指向的作品根目录创建 `mis/requires.txt`。每行一个能力名。多个作品可以共用同一插件。不要在文件中填写 DLL 名、路径或版本号。

例如，下面的声明让一部作品使用事件视频和游戏音乐。

```text
eventfilm
music
```

在官方启动器里启用该作品。改过声明后重新启动游戏。只使用现有插件时，无需修改安装索引、生成审核文件或重新构建宿主。

| 功能 | 最小配置 | 参考实现 |
| --- | --- | --- |
| 事件窗视频 | 声明 `eventfilm`，保留原事件的图片和文字，在媒体清单中关联贴图键与片源 | [海湾来讯](../examples/eventfilm/README.md) |
| 外交对话分段影片 | 逐选项播放需要另配对话路由。仅安装基础包时使用普通事件图位。配套宿主可按 `.video` 键选片 | [对话制作](../dialogue/README.md) |
| 动态文字 | 声明 `posttext`，在 `mis/controls.txt` 绑定控件与频道，准备供稿端 | [晨港值报](../examples/dawnwatch/README.md) · [请求和回件](../examples/posttext/README.md) |
| 音乐 | 声明 `music`，在效果块中使用游戏歌单里的曲名 | [选曲插件](../plugins/music/plugin.cpp) |
| 分镜 | 声明 `camera`，让观看者进入目标星系，再从其国家事件取景 | [脚本示例](../plugins/cinematography/README.md) · [MCP 工具](../tools/cinematography/README.md) |
| 本国新闻 | 安装 GalaxyInternet，声明 `posttext` 和 `local-news` | [国家事件](../distribution/parts/03-GalaxyInternet/documents/mod/galaxyinternet/events/gi_news.txt) · [本地供稿程序](../demos/galaxyinternet/playset/backend.py) |

## 组合示例

以下示例使用上面的两个能力。先按影片教程把自己的短片导出为 `mis/event_videos/report.mjf` 和静态首帧 DDS，并在作品的 `.gfx` 中将静图注册为 `GFX_report`。

1. 在已有国家事件中设置 `picture = GFX_report`，保留原有 `desc` 和选项。
2. 新建 `mis/event_media/report.txt`，写入下面的映射。事件打开时，播放器在原图位显示影片。

```text
GFX_report = "mis/event_videos/report.mjf"
```

3. 在选项效果中调用 `mis_play_song = "maintheme"`。把名称换成玩家已安装的歌单条目的 `name`，包括由其他 Mod 提供的曲目。不要使用翻译名、资源文件名或文件路径。

游戏音乐播放器还支持 `mis_pause_music = yes`、`mis_resume_music = yes`、`mis_next_song = yes` 和 `mis_stop_music = yes`。这些指令控制游戏歌单，影片本身的音轨由影片播放器处理。

## 从工程导出两套分镜

在仓库根目录使用 Python 3.11 或更高版本。导出只需标准库。

```console
python -B author/movie/build.py transit
python -B author/movie/build.py crossing
```

两个工程及对应的事件模板位于 [author/movie/work](../author/movie/work/)。输出目录为 `out/movie/`。每个工程都会导出脚本片段、解压版 Mod 和 ZIP。已有玩家包启用同名演示时，先停用原演示，避免重复加载同一个事件。

工程里的角色在事件执行时绑定到当前游戏对象。镜头轨迹由本机播放。多人游戏中，拍摄目标必须对观看者可见。导出本身无需运行游戏，实时预览还需配置本机 MCP 服务。

## 选择开发入口

- 使用已有能力时，先查[作品声明和插件加载](MOD_RESOURCES.md)。缺少原生插件时，检查安装包和游戏目录的 `mis.log`。
- 新增效果或触发条件时，从 [Hello 的注册代码](../examples/hello/hello.cpp) 和 [C 接口测试](../core/tests/hello.c) 开始。Hello、Beacon 和 Mailbox 是独立开发示例，需另行构建与安装。
- 修改随包组件时，按 [Windows 构建](BUILD-WINDOWS.md) 和 [离线打包](PACKAGE.md) 操作。分件内容来自 [distribution](../distribution/)，复用的文件由 [files.json](../distribution/files.json) 指向仓库里的源文件。
