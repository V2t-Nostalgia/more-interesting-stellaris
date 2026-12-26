<!-- SPDX-License-Identifier: MIT -->
# 海湾来讯 · 在普通国家事件里放自己的短片

先让一张图能开窗，再让同一张图播放视频。这个[单机小故事](mod/events/cove.txt)只有一个窗口、一个关闭选项。你提供有音轨的短片。示例只有文本，未附片源、首帧或播放器。**普通事件使用 DDS。动态画面和声音还需要已接好游戏的宿主与 eventfilm 插件。**

## 1 · 在自己的工作副本生成两件文件

准备 Python 3.9+、Pillow 10+ 和 PATH 上可用的 FFmpeg。把自己有权使用的短片命名为 clip.webm，放在仓库根目录，留在本地。用 Windows 命令提示符在该目录运行。第一行只用于新建工作副本，目标目录已存在就先换用空的工作位置。后两行不需要 C++ 工具链。

~~~bat
python -B -c "import shutil; shutil.copytree('examples/eventfilm/mod','out/cove')"
ffmpeg -hide_banner -i clip.webm -map 0:v:0 -map 0:a:0 -t 1 -f null -
python -B eventfilm/import.py clip.webm out/cove/mis/event_videos/buoy.mjf out/cove/gfx/event_pictures/buoy.dds 720 240
~~~

第二行检查第一条视频流和第一条音频流能否读出。第三行调用[仓内导入器](../../eventfilm/import.py)，打印 MJF 路径、宽、高、帧数、总字节。它会建目录并覆盖同名输出。换片时两件一起重做。失败时旧文件可能仍在，先在新副本确认成功再替换。

- **构图**　建议方形像素、横向 3∶1，主体靠中，边缘留给原窗遮罩。源片不必是 3∶1。导入器在指定画布内按比例缩放，缩放尺寸取偶数，居中补黑，不自动裁满。16∶9 在 720×240 上左右留黑，特别宽的片上下留黑。想填满请先自己裁片。
- **画布与原窗**　宽高各 2–2048，总像素最多 2,097,152，建议用偶数。画布是视频分辨率。导入器把补边后的第一帧在 JPEG 压缩前直接缩成 450×150 RGBA DDS。它不再次等比补边。选 3∶1 可以避免这次缩放改变比例。别用视频原尺寸的静图顶替，可能盖住标题和说明。
- **时间与声音**　按 30 fps 输出 1–900 帧，至多 30 秒，超出会拒绝。必须有音频流，静音轨可以，完全无轨会失败。第一条音轨转为 48 kHz 双声道有符号 16 位小端 PCM，每帧 1600 对采样即 6400 字节，短则补静音、长则裁到画面长度。需要另一条音轨时先在片源中调整。
- **容量**　MJF1 含逐帧 JPEG 和 PCM，单文件至多 16 MiB，受检资源快照合计至多 64 MiB。源片体积不能预测输出。不到 30 秒也可能超限，先缩画布或截短片段。循环无需复制帧。

## 2 · 对着目录接线

在 `out/cove/` 下逐一核对。链接打开仓内模板，新生成的两件只在工作副本里。

|文件|应看到什么|
|---|---|
|[descriptor.mod](mod/descriptor.mod)|Cove Dispatch，旁边直接是 common、events 等目录|
|[common/on_actions/cove.txt](mod/common/on_actions/cove.txt)|单机读档调用 covefilm.10|
|[events/cove.txt](mod/events/cove.txt)|隐藏入口给有母星的玩家国家发 covefilm.1，`picture = GFX_cove_buoy`|
|[interface/cove.gfx](mod/interface/cove.gfx)|spriteType 的 name 同为 `GFX_cove_buoy`，textureFile 指向 `gfx/event_pictures/buoy.dds`|
|gfx/event_pictures/buoy.dds|刚生成的 450×150 原窗首帧|
|[mis/event_media/cove.txt](mod/mis/event_media/cove.txt)|`GFX_cove_buoy = "mis/event_videos/buoy.mjf"`|
|mis/event_videos/buoy.mjf|刚生成的带音轨片包|
|[简中](mod/localisation/simp_chinese/cove_l_simp_chinese.yml) · [英文](mod/localisation/english/cove_l_english.yml)|标题、正文和首项各有对应键|

图键须三处完全相同。路径从 Mod 根开始，用正斜线，不写 out/cove。两个 mis 目录都只用直接子文件。清单用 UTF-8 无 BOM，每条映射独占一行。只给这扇窗用一个专属 sprite，别复用到别的控件。避免重复图键和指向同一图形定义的多个别名。[解析器](../../src/event_media.cpp)合并时同键可能被后项覆盖，格式错误可能令整份目录扫描失败。循环时用下面一行**替换**原映射。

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
python -B eventfilm/import.py clip.webm out/cove/mis/event_videos/light.mjf out/cove/gfx/event_pictures/light.dds 720 240
~~~

核对新的一对输出，打包时省去旧的 buoy.mjf 和 buoy.dds。不要并启改名前后两份 Mod。接到现有剧情时可去掉示例读档入口和隐藏事件，改由自己的国家事件引用新图键，保留 sprite、清单和生成的两件。

## 4 · 从静图到播放

1. 在本地 Mod 开发目录创建 Cove Dispatch，把工作副本的内容放进 `mod/cove/`。外层 `mod/cove.mod` 沿用内层描述符的名字和版本，另加 `path="mod/cove"`。启用此 Mod，重启后读取玩家有母星的单机存档。用简中应看到「海湾来讯」。入口设置全局标记 `covefilm_seen`，再测请用尚未触发的存档。
2. **先看静图。** 没有视频插件或没有相应接入时，只要普通事件和 DDS 正常，就能用原图与关闭选项。脚本不调用播放命令。想只发静态版，可保留事件、译文、sprite 和 DDS，省去媒体清单及 MJF。
3. **再核绑定。** [可选构建](../../README.md#optional-event-film-plugin)只产出插件等安装文件。还需要兼容的单机宿主提供世界生命周期、已核只读资源、专图呈现与撤回，并把实际事件图的可见期和音量交给[插件](../../eventfilm/plugin.cpp)。更换作者文件后由装配方重新核准输入，另起进程。仅复制 DLL 或改脚本无法补齐绑定。运行时使用 Windows WIC 和 WASAPI，无需原片或 FFmpeg。
4. **关窗。** 非循环播完停在最后提交的画面，窗口仍由玩家关闭。首项只关闭，不排后续事件。已验证环境中点叉会走首项。关闭或切窗时由宿主同步撤回并恢复原图绑定，停止播放。别把必须手动选择的剧情接到首项。

## 看症状找文件

- 没有窗，先看启用项、外层路径、存档标记、读档入口和 `logs/error.log`。有窗没图，先核 picture、sprite、textureFile 和 DDS 是否在同一份 Mod。
- 只有首帧，先核清单是不是多了一层目录、图键是否唯一、MJF 路径与扩展名、容量和装配方确认的版本。用有明显运动的自备片区分首帧与静止镜头。
- 没声音，先听源片第一条音轨，检查是否用错轨或静音轨，再核宿主音量与可用音频输出。无音频设备也可能影响播放。片头不对时检查两件是否来自同一次成功导入。

**证据范围**　这里的单窗模板只做了离线导入和文本接线核对。既有两场受检单机读档用的是另一套双窗剧情。首场按 GFX_news、GFX_mis_spectrum、GFX_news 播放，第二场改用 GFX_radio_pass、GFX_solar、GFX_radio_pass 并交换素材顺序，同时改了事件号、图键、DDS 和 MJF 路径。两场都经原生选项切换、次日重开、点叉关闭，暂停时仍能播放。这些记录不保证本模板在未接入的宿主上能播。
