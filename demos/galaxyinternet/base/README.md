# 银河网静图作者包

从仓库根目录运行，使用 Python 3.11 或更新版的标准库。选一个尚不存在的输出目录。构建和自测都可离线进行，无需游戏或图片工具。

    python -B demos/galaxyinternet/base/pack.py out/gi
    python -X utf8 -B demos/galaxyinternet/base/check.py out/gi

成功时构建会报告更新的新闻页数量（当前为 32）。自测解包确认六个控件，启动两个实际供稿进程，在临时信箱交错请求十次，打印回包、各进程负责的请求和 PASS。它用模拟日志检查无稿、首次通报和固定首条，另投一个无人认领的频道。临时会话随测试结束清理。此测试不覆盖游戏画面。

## 交给打包者

按表中顺序将四个 ZIP 解到同一隔离单机用户目录的 mod/，一级应有四个 .mod 和四个同名目录。只要原三包时省略最后一行和 tideport.py。保留随附的 MIT 许可。请安装构建结果，源码 mod/ 尚未合入新闻。

|包|播放集|占用的目录脚本（common/inline_scripts/gi/ 下）|
|---|---|---|
|galaxyinternet.zip|GalaxyInternet &#124; 银河日常|提供三个空位和原生页面|
|northpost.zip|北港夜报|featured.txt，左位|
|starletter.zip|星门来信|second.txt，中位|
|tideport.zip|潮汐星港|third.txt，右位|

目标为群星 4.6.2、简中、1280×720、界面比例 1.0。使用保留单机保护的 MIS 宿主，须支持多包资源审核、posttext、按页绑定文字和 mis_refresh_text。静图无需视频插件。仓库示例不提供整套游戏启动环境。

1. 逐包登记启用顺序、外置描述符、实际目录和包含 descriptor.mod 的整包文件摘要。修改后重新审核，冷启动。单份 tools/register_mod.py 输出只有一项 mod_resources，连续覆盖同一配置不会得到四包清单。
2. 宿主按已核验来源读取 galaxyinternet 和 tideport 各自的 mis/controls.txt，拒绝重名控件。主站林帖 gir4_p0body、gir4_r0post 对应 lin.departure，沈帖 gir4_p1body、gir4_r1post 对应 shen.watch，gir4_newstext 对应 news.contact。附站 tide_board 对应 tideport.arrivals。只读主包映射的宿主不能更新附站。
3. 将两个 Python 文件登记为站外本地进程，各频道只有一个应答者。启动器每局新建私有空目录 GAME/mis/mailbox，同级布局为 GAME/ 和 userdir/，仅用本场新建的 userdir/logs/game.log。传入信箱的规范绝对路径，以下 BOX 代表该目录。启动器分别保持两条标准输入管道打开，到游戏退出再关闭。手工试跑可在两个终端各去掉 --until-eof，用 Ctrl+C 结束。

       python -X utf8 out/gi/responder.py BOX --until-eof
       python -X utf8 out/gi/tideport.py BOX --until-eof

4. 每次启动只读一局。主进程只答双帖和新闻，附站只答到站牌。不要同时启动单独新闻示例的过滤器或应答器。外部文字只在本机显示，不参与模拟或触发操作。

## 玩家路径

读入有母星的人类单机存档。首页看林小满、沈上尉两帖，进入林帖回复页点圆箭头可换稿，返回后沿用频道缓存。沈帖独立取稿，示例没有单独的沈帖刷新按钮。

关闭网站后可从本国星球的决议“打开银河网”随时重开。银河新闻初始无稿。若在原版政策页将首次接触协议改为谨慎或积极，重开新闻点圆箭头，显示本局首次有效通报和日期。效果文字按 4.6.2 固定，政策冷却由游戏决定。

首页 → 发现网站 → 进入潮汐星港。点顶部圆箭头看 03 号廊桥改为 07 号，左箭头回目录，重进保留新稿。再刷新可读到靠泊。到站牌为本地虚构消息。

## 改成自己的站

保留原三家并新增第四站时，按[分页目录说明](../directory/README.md)装配。下方右位替换仅用于接替原有站点。

- [双帖输入](posts.py) 的 feeds 决定轮换。[构建器](pack.py) 使用 [新闻合入脚本](../news/joint.py) 加入政策事件、重开决议、映射、刷新和报道逻辑。若修改双帖程序的结构，同步检查合入脚本的文本匹配并重跑自测。
- 复制[潮汐星港模板](../tideport/README.md) 到自己的作者目录，替换右位包。改站名、描述符、命名空间、正文框和供稿频道。用模板自己的 pack.py 打包，单独登记新包及其 responder.py。保留 gi_site_c 与返回 gir4.7，右位同时只启用一家。原三包不必重写。
- [逐图来源](ART.md) 列出自制纹理及摘要。本站目录内代码、文档和 Mod 资源使用 [MIT](../../../LICENSES/MIT.txt)，含无行内标记的文件。游戏内字体、着色器及图标按名称引用，未附游戏资源。
