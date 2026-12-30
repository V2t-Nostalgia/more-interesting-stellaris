# 外交事件的整幅视频图位

这是离线创作工具。逐选项播放需要额外接入[对话路由](route.hpp)的宿主。R30 的[影片插件](../eventfilm/plugin.cpp)按图键匹配，单独安装 `01-MIS` 不会解析本文的复合键。普通事件请用[海湾来讯](../examples/eventfilm/README.md)。

在配套测试环境中，在已启用的解包作品根目录的 `mis/requires.txt` 单独写一行 `eventfilm`，保留其他能力。见[运行声明](../docs/MOD_RESOURCES.md)与[双作品练习](../examples/orbits/README.md)。图位工具不依赖作品目录。运行时沿用原版事件、原生显示和同步选项，画面与声音不参与剧情判断。

## 现有 Mod 加片

在仓库根执行。按[单片教程](../examples/eventfilm/README.md)准备 Python、Pillow 和 FFmpeg。默认生成 MJF1，保留源时间则追加 `--source-time` 并准备 ffprobe。下列命令中的 GAME 和 MOD 分别替换为本地 4.6.2 游戏根目录和独立工作副本（例如 `out/harbor`），路径含空格时加引号。先用空的界面工作目录生成图位，已有同名 GUI 的项目按下节合并。

~~~powershell
python -B dialogue/mount.py GAME MOD
~~~

命令从本机外交窗读出原画位置，从原生遮罩读出尺寸，输出宽和高。选用同宽高比的片源，按这两个数字运行现有导入器。例如在 PowerShell 中将输出宽高分别赋给 $W 与 $H，已准备好目标目录时可执行下列命令。海报输出放在创作目录，不要覆盖透明 DDS。

~~~powershell
python -B eventfilm/import.py arrival.mp4 MOD/mis/event_videos/arrival.mjf out/work/arrival.dds --window $W $H
python -B eventfilm/import.py answer.mp4 MOD/mis/event_videos/answer.mjf out/work/answer.dds --window $W $H
~~~

另存作者声明 out/movies.txt，放在 Mod 的媒体扫描目录外。入口键取事件 ID，原窗追问取 option 的 name。均只在末尾加 .video。

~~~pdxscript
dialogue_videos = {
    harbor.1.video = "mis/event_videos/arrival.mjf"
    harbor.ask.video = "mis/event_videos/answer.mjf"
}
~~~

原版声明可以保留任意正文键。将以下事件保存为 `MOD/events/harbor.txt`，由自己的剧情调用。

~~~pdxscript
namespace = harbor
country_event = {
    id = harbor.1
    title = harbor.title
    desc = welcome_at_dusk
    diplomatic = yes
    picture_event_data = { portrait = root.species room = root }
    is_triggered_only = yes
    option = {
        name = harbor.ask
        response_text = message_from_the_pier
        is_dialog_only = yes
    }
    option = { name = harbor.leave default_hide_option = yes }
}
~~~

~~~powershell
python -B dialogue/compile_dialogue.py MOD MOD/events/harbor.txt out/movies.txt MOD/mis/event_media/harbor.txt
~~~

核对生成的清单、作品的能力声明与外层描述符的 path，在播放集启用并重启。安装后玩家不用 Python、外部控制器或回采。换片只需更新影片和源声明，再生成清单并重启。只换翻译不改视频键。更改事件 ID、选项名或选项顺序后必须用生效脚本重新生成，其他包若覆盖选项也要重新核对。候选只解析文件里直接写出的 country_event 和字面量选项。宏和内联选项须先展开。竖线分隔的行是内部输出，不手写。

## 界面合并

mount.py 在 Mod 内生成 interface/diplomacy_event_view.gui、interface/mis_dialogue.gfx 和 gfx/event_pictures/mis_dialogue.dds。它会写入这三个文件，不对游戏目录操作。自己的 GUI 应保留原名为 portrait_background 的原画区，放入同位置、同遮罩的 mis_film，层次在原人物、图徽和布景之上。原版窗框轮廓由遮罩保留。共用这一层即可，不需要每段建图位。一个安装组合只应有一个生效的同路径 GUI。请勿分发原版文件。

无键或编译时影片不存在，生成器会省略对应行，保留原生画面和文字。检查输出是否只剩 `# static fallback`。未绑定或重复的映射会报错。文件名只用英文字母、数字、下划线或短横线，后缀为 `.mjf`。更新影片或脚本后重跑编译并重启。共享图位不保证能同时显示多个外交窗。
