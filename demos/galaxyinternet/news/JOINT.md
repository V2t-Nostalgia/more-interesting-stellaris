# 双帖站接入本国简报

在包含本示例的仓库根目录执行下列命令。输入是已有 GalaxyInternet 双帖站的 Mod 根与配套双帖 responder.py，输出目录须不存在。只在已验证的 R11 结构上使用。脚本沿用输入站已有的资产，不会自行下载影片。对外示例请给静图版输入。

    python -B demos/galaxyinternet/news/joint.py SITE PEER.py OUT

输出 OUT/site 为新 Mod 根，保持原描述符的路径与载入次序，重新登记和审核资源。将 OUT/responder.py 作为唯一的站外供稿进程，使用 Python 3 运行，参数为本次会话的新目录 GAME/mis/mailbox 和 --until-eof，启动器持有其标准输入直到游戏退出。另传 --country 加本机十进制国家号，安装配套 gi_country 和 posttext 插件与词表，一次启动只载入一局。不要同时运行独立新闻版的 source.py 或 responder.py。

现有 GUI 的 gir4_newstext 绑定 news.contact。新闻页顶部圆箭头先调用原生脚本词 mis_refresh_text，再回原新闻页。首次取文与刷新各使用原有信箱协议。应答器在新闻请求时检查本场首次有效通报，沿用 source.py 的信箱格式和 responder.py 的两行稿。无稿时有明确提示。只认第一次接触协议的首次谨慎、积极或攻击性变更。林、沈频道与网站导航保持原状。

关闭网站，从原版政府政策页改变第一次接触协议。用本国星球的“打开银河网”决议重开，进入银河新闻并点顶部圆箭头。对照政策、请求与原窗。不会在网站里修改政策。原版政策冷却仍生效。
