# 两部独立对话

联机时原版不派发单人读档事件。让时间跨月，`on_monthly_pulse` 为符合条件的玩家国家启动示例。下文的延迟从触发日算起。同一存档中已触发的国家不会每月重跑。

示例依赖根目录的 dialogue 工具和支持该路由的媒体装配。示例只在打包机使用 Pillow 与 NumPy。游戏原文件留本机。

~~~powershell
python -B examples/orbits/demo.py GAME gray out/signal
python -B examples/orbits/demo.py GAME tidal out/tidal
~~~

每次选择一包安装并重新做资源登记。两者只为分别演示，含同路径的外交窗和读档入口。使用隔离存档。灰风在读档进入 403，依次前进，405 选第一项，406 问能力与名字，最后一项会触发原版剧情。潮声站自带事件、选项、回答和中文本地化。第一问有片，第二问缺文件，第三问无键，之后可再问或离开。原版效果与原文不由影片产生。

gray.txt、tidal.txt 是作品源。clips.py 直接按原画遮罩宽高生成六段同宽高比的原创星体动画和扫频声。它们不参与播放器编译。换项目只需自己的事件、资源和声明，整个 examples/orbits 可移除。不要把这里的读档事件、片长或图案当作接口要求。
