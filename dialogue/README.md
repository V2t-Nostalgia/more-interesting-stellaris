# 外交事件的整幅视频图位

适用于支持对话路由的单机宿主和 eventfilm。图位工具不依赖作品目录。运行时沿用原版事件、原生显示和同步选项，画面与声音不参与剧情判断。

## 现有 Mod 加片

在打包机器准备 Python、Pillow 与已有的 eventfilm 影片导入器。GAME 为游戏根目录，MOD 为独立的 Mod 工作副本。先用空的界面工作目录生成图位，已有同名 GUI 的项目按下节合并。

~~~powershell
python -B dialogue/mount.py GAME MOD
~~~

命令从本机外交窗读出原画位置，从原生遮罩读出尺寸，输出宽和高。选用同宽高比的片源，按这两个数字运行现有导入器。例如把输出宽高记作 $W 与 $H，已准备好目标目录时可执行下列命令。海报输出放在创作目录，不要覆盖透明 DDS。

~~~powershell
python -B eventfilm/import.py arrival.mp4 MOD/mis/event_videos/arrival.mjf work/arrival.dds --window $W $H
python -B eventfilm/import.py answer.mp4 MOD/mis/event_videos/answer.mjf work/answer.dds --window $W $H
~~~

另存作者声明 movies.txt，放在 Mod 的媒体扫描目录外。入口键取事件 ID，原窗追问取 option 的 name。均只在末尾加 .video。

~~~pdxscript
dialogue_videos = {
    harbor.1.video = "mis/event_videos/arrival.mjf"
    harbor.ask.video = "mis/event_videos/answer.mjf"
}
~~~

原版声明可以保留任意正文键。以下事件由自己的剧情调用。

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
python -B dialogue/compile_dialogue.py MOD MOD/events/harbor.txt movies.txt MOD/mis/event_media/harbor.txt
~~~

重新登记已启用的实际资源。安装后玩家不用 Python、外部控制器或回采。换片只需更新影片和源声明，再生成登记。只换翻译不改视频键。更改事件 ID、选项名或选项顺序后必须用生效脚本重新生成，其他包若覆盖选项也要重新核对。候选只解析文件里直接写出的 country_event 和字面量选项。宏和内联选项须先展开。竖线分隔的行是内部输出，不手写。

## 界面合并

mount.py 在 Mod 内生成 interface/diplomacy_event_view.gui、interface/mis_dialogue.gfx 和 gfx/event_pictures/mis_dialogue.dds。它会写入这三个文件，不对游戏目录操作。自己的 GUI 应保留原名为 portrait_background 的原画区，放入同位置、同遮罩的 mis_film，层次在原人物、图徽和布景之上。原版窗框轮廓由遮罩保留。共用这一层即可，不需要每段建图位。一个安装组合只应有一个生效的同路径 GUI。请勿分发原版文件。

没有对应视频键或登记时没有指定文件，该段仍显示原生画面和文字。现有宿主仍会拒绝审核后丢失或被修改的文件，应重新登记。这不改变其他尺寸或比例的处理，不保证同时显示多个共享图位的外交窗。这里只提供已有路由的候选实现，不冻结接口。
