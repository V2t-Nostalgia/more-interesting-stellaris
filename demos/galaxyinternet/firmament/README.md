# 银河网原生皮肤 · 作者操作

联合版请先读 ../playset/REBUILD.md，制作脚本从外部素材目录暂存配图。单独换肤时，把已获授权的 portraits 和 scenes 放在 skin.py 同级，然后从 galaxyinternet 目录运行。先按 follow/MEDIA.md 生成并检查主站，若用连续阅读版，先以 stream.py 生成 stream.zip，否则以下将 stream.zip 换为 followed.zip。生成环境使用 Python 3.13、Pillow 12.2、NumPy 2.3.5 和 FFmpeg。每步写到新文件。使用受信任的本地素材。

```powershell
python -B ../../eventfilm/import.py INPUT.mp4 post.mjf post.dds --window 320 180 --fit contain
python -B firmament/media.py stream.zip framed.zip post.mjf post.dds
python -B firmament/skin.py framed.zip themed.zip msyhbd.ttc
python -B follow/bindings.py themed.zip
```

将新闻、居民与热榜内容装入 themed.zip 的副本得到 ready.zip。静态样站无需此步，以下直接用 themed.zip 作输入。

```powershell
python -B firmament/finish.py ready.zip base-media.zip
```

从最终 base-media.zip 展开同一份主站再建目录、核准清单、安装和核验。以上工具只在作者制作时运行，玩家不需要工具或片源。不要分发测试影片、其首帧和含片主包。

## 贴图与排版

- 原图位起点在 (283,212)，下方按钮从 y=393 开始。示例原片为方像素 1280×720，按四分之一边长导入，素材固有的画内遮幅和角标完整保留。旧片已在两侧填黑，须从自己的原片重导。其他片源根据显示宽高比选择正文宽度和可用高度内的整数画布，保持 contain。media.py 只替换 post.mjf 与 post.dds，匹配尺寸后复用 mis_film 和 GFX_gir4_postfilm。若要更大的片幅，同步调整帖子布局、选项位置和后续帖偏移。
- 正文、热榜、数字、按钮都保留原生控件。cg_16b 正文和 malgun_goth_24 大字由游戏提供。第三个参数是作者本地中文字标字体，只渲染银河网三个字。天空和行星为程序插画，不声称取自本局坐标。
- portraits 下的原创图来自本轮生成的科幻角色图集。林小满、沈上尉、咕噜、周夏、阿洛、南乔、舰桥值班员分别对应 0、1、2、4、6、7、8。作者可直接替换同名方形 PNG。个人头像圆形，合作社、通讯社、潮汐台使用程序绘制的方形标记。头像索引与发帖人绑定，切换关注不改变身份。换人物时同步检查 speaker 的回复映射和配套简中样文。
- finish.py 只处理本模板的装饰头像。正文、引用、动态来源、选项和本地化文本原样保留。沿用样站 §L 人名开头的短评；若作者改为来源说明、清空短评或改变署名语法，此步省略对应小头像。
- scenes 下的独立场景插图来自本轮原创图集。果园、观测站和轨道电梯各自存放。贴图内容是样站配图，不代表模拟事实。第二帖上方的分隔线以原生图标跟随作者的位置。
- 联合版可能把本地页换成通讯社。finish.py 读取实际 text 引用，省略空计数前的装饰图标及说明前的人像。它不删文本框和按钮，不对热榜排序。要加新字段，请先与内容作者核对控件名和绑定。
