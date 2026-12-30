<!-- SPDX-License-Identifier: MIT -->
# 海湾来讯 · 在普通国家事件里放自己的短片

动态版面向 Stellaris 4.6.2 和 R30 的 `01-MIS`。[模板声明](mod/mis/requires.txt)已写入 `eventfilm`。沿用已有作品时，在该作品根目录的 `mis/requires.txt` 另起一行写入它。安装和排错见[资源声明](../../docs/MOD_RESOURCES.md)。第二个独立作品见[双 Mod 示例](TWO_MODS.md)。

联机时原版不派发单人读档事件。让时间跨月，`on_monthly_pulse` 为符合条件的玩家国家启动示例。下文的延迟从触发日算起。同一存档中已触发的国家不会每月重跑。

先让一张图能开窗，再让同一张图播放视频。这个[小故事](mod/events/cove.txt)只有一个窗口、一个关闭选项。你提供有音轨的短片。示例只有文本，未附片源、首帧或播放器。**普通事件使用 DDS。动态画面和声音还需要已接好游戏的宿主与 eventfilm 插件。**

## 1 · 在自己的工作副本生成两件文件

准备 Python 3.9+、Pillow 10+ 和 PATH 上支持 `-fps_mode passthrough` 的 FFmpeg。保留源时间还要准备同套 `ffprobe`。示例用仓库根目录中的本地短片 `clip.webm`。请使用有权使用的片源，保留实际扩展名。带音轨的 MP4 已实测可导入。把下方所有命令中的 `clip.webm` 换成你的文件路径，路径有空格时加双引号。用 Windows 命令提示符在该目录运行。第一行只用于新建工作副本，目标目录已存在就先换用空的工作位置。后两行不需要 C++ 工具链。

~~~bat
python -B -c "import shutil; shutil.copytree('examples/eventfilm/mod','out/cove')"
ffmpeg -hide_banner -i clip.webm -map 0:v:0 -map 0:a:0 -t 1 -f null -
python -B eventfilm/import.py clip.webm out/cove/mis/event_videos/buoy.mjf out/cove/gfx/event_pictures/buoy.dds --window 450 150
~~~

第二行检查第一条视频流和第一条音频流能否读出。第三行调用[仓内导入器](../../eventfilm/import.py)，打印 MJF 路径、宽、高、帧数、总字节。它会建目录并覆盖同名输出。换片时两件一起重做。失败时旧文件可能仍在，先在新副本确认成功再替换。

打开生成的 `buoy.dds` 看一眼。缺插件时，玩家会看到这张静图。如果片头从黑场淡入，首帧可能几乎全黑。需要更清晰的静图时，可以把片头裁到合适的画面，再一起生成两件文件。

### 按图位导出

`--window 宽 高` 取窗口中原静图的像素尺寸。MJF 和 RGBA DDS 都用这一尺寸。静图来自第一帧压成 JPEG 之前的同一画面，解码后的颜色可能略有差别。宽高各 2–2048，总像素最多 2,097,152。普通事件用 450×150，别用源片尺寸撑大原图。主体靠中，边缘留给遮罩。

- 默认 `--fit contain` 保留完整画面，等比缩放、居中补黑。16∶9 横片放进 450×150 时左右留黑，字幕还能保留。
- 要填满图框，在命令末尾加 `--fit cover`。它从中间取景，16∶9 放进这两个宽框都会裁掉上下部分。先检查首帧和字幕位置。尺寸落到整数像素时两侧可差一个像素。

自建框也能用同一条源片。以银河网的 540×177 图位为例，下面只生成独立资源。把清单指向 `mis/event_videos/post.mjf`，视频专用 sprite 的 textureFile 指向 `gfx/gir4/post.dds`，保留其他图键共用的原静图。奇数高度照填，不要量旧片去黑边后的区域。自建窗口仍需宿主支持。

~~~bat
python -B eventfilm/import.py clip.webm out/galaxyinternet/mis/event_videos/post.mjf out/galaxyinternet/gfx/gir4/post.dds --window 540 177
~~~

旧命令末尾的 `720 240` 仍生成 720×240 影片，首帧固定缩成 450×150。旧画布比例偏离 3∶1 时静图会变形。改用新方式时把这两个数字整体替换为 `--window 宽 高`，不要混写。两种尺寸写法都可选择下面的时间模式。

### 时间与声音

- 默认生成 MJF1，转换为恒定 30 fps。每帧对应 1,600 对采样，合计 6,400 字节 PCM。
- 在导入命令末尾加 `--source-time` 可生成 MJF2，保留源帧间隔，适合变帧率素材。导入器用 `ffprobe` 读取第一条视频流的逐帧时间戳及末帧时长，换算到 48 kHz 采样边界。时间不能为负，边界必须严格递增，解码帧数须与时间表一致。声音先开始时首帧从零时刻显示。缺时间信息时可先修复片源，或选择固定帧率。
- 两种模式都须至少一帧和一条音轨。静音轨可用，完全无轨会失败。第一条音轨转成 48 kHz 双声道有符号 16 位小端 PCM，短则补静音，长则裁到影片结束。换轨请在片源中完成。
- 逐帧 JPEG、索引和 PCM 的实际容量取决于画面、帧数和时长。导入器不按固定片长或文件大小截断，帧数和每帧 JPEG 长度仍须能用无符号 32 位整数表示。为临时输出、成片和首帧留出磁盘空间，长片还要考虑索引内存及读取成本。循环播放无需复制帧。

要用源时间，可用下面第一行替换前面的导入命令。两种输出都能用第二行[离线检查](../../eventfilm/inspect_movie.py)格式、尺寸、帧数、时长和音频区长度。检查器抽查首、中、尾帧的解码，实际图位与听感仍需另核。

~~~bat
python -B eventfilm/import.py clip.webm out/cove/mis/event_videos/buoy.mjf out/cove/gfx/event_pictures/buoy.dds --window 450 150 --source-time
python -B eventfilm/inspect_movie.py out/cove/mis/event_videos/buoy.mjf
~~~

## 2 · 对着目录接线

在 `out/cove/` 下逐一核对。链接打开仓内模板，新生成的两件只在工作副本里。

|文件|应看到什么|
|---|---|
|[descriptor.mod](mod/descriptor.mod)|Cove Dispatch，旁边直接是 common、events 等目录|
|[common/on_actions/cove.txt](mod/common/on_actions/cove.txt)|单人读档或多人月度脉冲调用 covefilm.10|
|[events/cove.txt](mod/events/cove.txt)|隐藏入口给有母星的玩家国家发 covefilm.1，`picture = GFX_cove_buoy`|
|[interface/cove.gfx](mod/interface/cove.gfx)|spriteType 的 name 同为 `GFX_cove_buoy`，textureFile 指向 `gfx/event_pictures/buoy.dds`|
|gfx/event_pictures/buoy.dds|刚生成的 450×150 原窗首帧|
|[mis/requires.txt](mod/mis/requires.txt)|单独一行 `eventfilm`|
|[mis/event_media/cove.txt](mod/mis/event_media/cove.txt)|`GFX_cove_buoy = "mis/event_videos/buoy.mjf"`|
|mis/event_videos/buoy.mjf|刚生成的带音轨片包|
|[简中](mod/localisation/simp_chinese/cove_l_simp_chinese.yml) · [英文](mod/localisation/english/cove_l_english.yml)|标题、正文和首项各有对应键|

图键须三处完全相同。路径从 Mod 根开始，用正斜线，不写 out/cove。`mis/event_media/` 和 `mis/event_videos/` 只用直接子文件。清单用 UTF-8 无 BOM，每条映射独占一行。只给这扇窗用一个专属 sprite，别复用到别的控件。避免重复图键和指向同一图形定义的多个别名。[解析器](../../src/event_media.cpp)合并时同键可能被后项覆盖，语法错误会跳过该行并在 `mis.log` 记录 `skipping mapping`，读不到的清单会单独跳过。循环时用下面一行**替换**原映射。

~~~text
GFX_cove_buoy = { file = "mis/event_videos/buoy.mjf" loop = yes }
~~~

## 3 · 给自己的剧情换名

例如把浮标改成灯塔。在工作副本同步做以下三处编辑，保持大小写和引号。事件号、译文键和清单文件名可以不变。

|位置|换成|
|---|---|
|events/cove.txt 的 picture|`GFX_cove_light`|
|interface/cove.gfx 的 name 和 textureFile|`"GFX_cove_light"` 和 `"gfx/event_pictures/light.dds"`|
|mis/event_media/cove.txt 的整条映射|`GFX_cove_light = "mis/event_videos/light.mjf"`|

~~~bat
python -B eventfilm/import.py clip.webm out/cove/mis/event_videos/light.mjf out/cove/gfx/event_pictures/light.dds --window 450 150
~~~

核对新的一对输出，打包时省去旧的 buoy.mjf 和 buoy.dds。不要并启改名前后两份 Mod。接到现有剧情时可去掉示例读档入口和隐藏事件，改由自己的国家事件引用新图键，保留能力声明、sprite、清单和生成的两件。

## 4 · 从静图到播放

1. 在本地 Mod 开发目录创建 Cove Dispatch，把工作副本的内容放进 `mod/cove/`。外层可直接使用 [cove.mod](cove.mod)，其中 `path="mod/cove"` 指向同名目录。启用此 Mod，重启后读取玩家有母星的存档。用简中应看到「海湾来讯」。入口设置国家标记 `covefilm_seen`，再测请用尚未触发的存档。
2. **先看静图。** 没有视频插件或没有相应接入时，只要普通事件和 DDS 正常，就能用原图与关闭选项。脚本不调用播放命令。想只发静态版，可保留事件、译文、sprite 和 DDS，省去媒体清单及 MJF，并从本作声明去掉 `eventfilm`。
3. **再核绑定。** 启用解包的动态版并重新启动。查程序旁 `mis.log` 中的 `loaded capability eventfilm -> eventfilm.dll` 和 `committed eventfilm`。世界、挂载资源、实际图位与可见期由平台交给[插件](../../eventfilm/plugin.cpp)。修改作品后重启即可，无需重建插件或登记文件摘要。播放使用 Windows WIC 和 WASAPI，无需原片、FFmpeg 或 ffprobe。开窗自动播放，游戏暂停时短片继续。点“已收到，结束通信。”可关窗停声。

4. **关窗。** 非循环播完停在最后提交的画面，窗口仍由玩家关闭。首项只关闭，不排后续事件。已验证环境中点叉会走首项。关闭或切窗时由宿主同步撤回并恢复原图绑定，停止播放。别把必须手动选择的剧情接到首项。

## 看症状找文件

- 没有窗，先看启用项、外层路径、存档标记、读档入口和 `logs/error.log`。有窗没图，先核 picture、sprite、textureFile 和 DDS 是否在同一份 Mod。
- 只有首帧，先核清单是不是多了一层目录、图键是否唯一、MJF 路径与扩展名、检查器输出和日志中的资源跳过原因。用有明显运动的自备片区分首帧与静止镜头。
- 没声音，先听源片第一条音轨，检查是否用错轨或静音轨，再核宿主音量与可用音频输出。无音频设备也可能影响播放。片头不对时检查两件是否来自同一次成功导入。

**以往单机记录**　《海湾来讯》模板已在 Stellaris 4.6.2 的原单人环境中验证。装有播放插件时，读档后原生窗口在游戏暂停时自动播放带声短片。完整播放和中途点选项关闭均通过。仅移除播放插件后，窗口显示导入生成的 DDS，选项仍能关闭窗口。另两组双窗事件验证了切换、次日重开和点叉关闭。
