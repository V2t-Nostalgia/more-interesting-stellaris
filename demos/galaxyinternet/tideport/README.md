# 潮汐星港 · 第三站模板

此例给已有 GalaxyInternet 目录加一块到站牌。站主用独立 Python 进程发布虚构的白鹭号行程，时间为文案中的港口时间。只在本机显示。站点不读取游戏数据，也不向游戏发指令。

## 玩家安装

1. 使用提供“发现网站”三位置目录的基础 Mod 和支持此站的 posttext 宿主。原版启动器只负责启用 Mod，动态更新另需下表中的登记。不能直接往已冻结的整合包里加文件。
2. 将站点 ZIP 解到单机用户目录的 mod/。直接看到 tideport.mod 和 tideport/ 即可，勿多套一层目录。示例播放集顺序为 GalaxyInternet | 银河日常、北港夜报、星门来信、潮汐星港。旧站保留原件。不要同时启用另一家占右位的站。
3. 启动器为本次会话准备空的私有信箱并运行本站供稿。进入有母星的单人存档，首页点“发现网站”，选右下“进入潮汐星港”。首次看到 03 号廊桥，点顶部圆箭头后改为 07 号。点左箭头回目录，再进仍显示 07 号。再点圆箭头可看靠泊消息。最后一条保留到重启。停订时退出游戏，禁用本站并撤掉对应的供稿和登记。

## 作者和打包者登记

|负责方|登记值|
|---|---|
|目录维护者|右位 common/inline_scripts/gi/third.txt，入口 gi_site_c。站点内部名 tideport，事件 tideport.1。这个文件只覆盖基础包的空位，不写入基础包。|
|播放集维护者|按顺序登记每份描述符和解包目录，包含本站所有文件及其审核摘要。刷新清单后冷启动。改文案、版式或资源后重新审核。|
|宿主维护者|从已核验的 tideport/mis/controls.txt 读取 tide_board=tideport.arrivals，交给 posttext。启用原生 mis_refresh_text。若主站也有动态框，需要合并核验过的不同控件声明，拒绝重名。只支持主包声明的宿主还需接入附站。|
|本地供稿|登记一个 tideport.arrivals 应答者。由启动器在本局空信箱就绪后启动，退出游戏时结束。不要让其他应答者处理这个键。|

从模板目录运行，BOX 替换为本局程序目录里的 mis/mailbox。Python 3.11 以上，无第三方依赖。前两条用于作者自测和打包，第三条用于独立运行。启动器也可附加 --until-eof 并持有标准输入至本局结束。

    python -B test_site.py
    python -B pack.py tideport.zip
    python -B -X utf8 responder.py BOX

打包只收 mod/。将 responder.py 单独交给本地启动器。请求号与频道按 [posttext 示例](../../../examples/posttext/README.md) 原样返回。每次启动只载入一局。一局中途重启供稿程序会重置行程。未收到首份应答时显示“港务台尚未接通。”，已有成功稿时沿用缓存。

## 换成自己的内容

- **换站名**　同步修改两个描述符的 name 和 [简中文稿](mod/tideport/localisation/simp_chinese/tideport_l_simp_chinese.yml) 的入口及标题。保留简中 UTF-8 BOM。创建不同站点时另约站位、内部名、控件名和频道，同时更名目录、路径、事件、GUI 和本地化键。不要并装同一个第三位模板的两个副本。
- **换版式**　改 [页面](mod/tideport/interface/tideport.gui) 末尾的 tide_art、tide_title、tide_board 等。图位引用基础包的 GFX_gir4_media6，也可换成 GFX_gir4_media2。正文用顶层 instantTextBoxType，字号 24，宽 800 高 92。保留按钮次序、选项容器和后退目标 gir4.7。
- **换供稿**　改 [responder.py](responder.py) 的 BULLETINS 或 bulletin 函数。每次请求两行纯文本，每行最多 192 个 UTF-8 字节，还要检查排版。不要插入脚本或格式标记。换频道时一并改 [声明](mod/tideport/mis/controls.txt) 和 [事件](mod/tideport/events/tideport.txt)。只有圆箭头先调用刷新词再重开本页，进站和后退都不手动请求。
