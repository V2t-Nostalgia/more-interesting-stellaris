# 按启用列表装配银河网

装配者只选底座和站点。工具读取各包声明，重建一份原生分页目录，生成资源登记、正文映射和待审的供稿清单。**不会启动游戏、导入作品代码或运行供稿程序。** 运行时仍需玩家核准的单机宿主、插件及供稿程序。

## 选择与重建

在仓库根使用 Python 3.11+ 标准库。静图底座已有时跳过第一行。下例假设两位作者分别交了 works/aurora 和 works/beacon，目录结构见下节。只装内置站时，删掉两个作品路径即可。

    python -B demos/galaxyinternet/base/pack.py out/gi
    python -I -B demos/galaxyinternet/playset/build.py --static out/gi out/both northpost starletter tideport works/aurora works/beacon orchard
    python -I -B demos/galaxyinternet/playset/build.py --static out/gi out/left northpost starletter tideport works/beacon orchard

每次指定新的输出目录。基础包固定启用，northpost、starletter、tideport 仍使用原生第一页各自的入口。扩展站和内置 orchard 按列出顺序从第二页排列。第二条命令中气象台、海雾电台、果园分别在第 2、3、4 页。最后一条撤掉气象台，电台与果园自动前移。没有扩展站时，不生成也不启用 giindex。

媒体底座用自己的原包及旧站，不能把静图目录移植过去。假设 out/media 已备齐下列输入。

    python -I -B demos/galaxyinternet/playset/build.py --media out/media out/film northpost starletter tideport works/aurora works/beacon orchard

- --static 读取 [基础打包器](../base/pack.py) 的输出，包含 galaxyinternet.zip、所选旧站 ZIP、responder.py 和启用星港时的 tideport.py。
- --media 读取[配套基础 ZIP](../film-directory/compose.py) base-media.zip、同目录的 mod/ 原包树、responder.py 和星港 station.py。mod/ 内须有基础包、所选旧站和各自的外置描述符。媒体基础包必须和 ZIP 内容相同。若选 orchard，要求已有果园与本版模板一致。媒体资源留原处。
- 只交付给与所选底座匹配的宿主。静图模式不填充空视频。所有来源和输出放在同一盘，保留相对目录关系。

## 站主交什么

    works/aurora/
        mod/aurora.mod
        mod/aurora/descriptor.mod
        mod/aurora/site.json
        mod/aurora/events/aurora.txt
        mod/aurora/interface/...
        mod/aurora/localisation/...
        mod/aurora/mis/controls.txt
        responder.py

交付单个作品源码根。若用起站模板，直接交其输出根即可。工具忽略作者自带的 packages/ 和旧目录。遵循[分页声明](../directory/README.md)，文件夹名作为唯一站点 ID。例如气象台使用下面的声明。

    {"name":"远航气象台","image":"GFX_gir4_media2","entry":"aurora.1"}

事件沿用样例的独行 id 和 inline_script = gi/return_aurora。动态站控件表使用 UTF-8 无 BOM，每行如 aurora_body=aurora.sky，页面使用同频道 mis_refresh_text = { channel = "aurora.sky" }。每站一份独立 responder.py，按现有信箱协议仅答本站频道。静态扩展省去控件表和供稿程序。装配器按上述模板检查入口与刷新声明，不解析任意游戏脚本。

同一站的多个正文框可共享频道。重复控件、跨包重用频道、重复站点、控件与供稿不成对均拒绝。沿用现有上限，含基础包、目录包共 32 包，最多 32 个控件，合并表最多 4096 字节，控件名不超过 15 字符，频道不超过 48 字符。

## 交接与批准

|产物|使用方式|
|---|---|
|sources.json|按启用顺序列出包来源、外置描述符摘要、控件表摘要、扩展站声明及页号。路径相对输出目录。zip 指向原包或 packages/ 新包。mod_root 指向已有 mod/，只取指定目录与同名 .mod。|
|packages/|仅含需打包的站与新目录。实装按 sources.json，勿把整份作者目录放进游戏。|
|resources.json|包含 mod_resources 和 local_sites。由交付方核验后写入自己的可信资源配置，保留宿主、版本、插件及单机保护。|
|dlc_load.json|按实际登记次序启用外置描述符。供隔离单机配置使用，不覆盖玩家原有设置。|
|controls.txt|按登记顺序合并的审阅副本。宿主仍从各包核验过的原声明合并并对照，避免把来源改成主站。|
|review.json|底座类型、启用顺序、上述清单的摘要及每个进程的归属、频道、脚本路径、摘要和参数。每项 approved 均为 false。|

1. 玩家选择启用包，查看站点来源、代码、所需能力和每个供稿程序。仅在逐项同意后，由可信装配者在输出目录之外保留批准记录、构建时显示的 review.json 摘要和批准的程序摘要。不要编辑 review.json 自行授信。任何改动或撤站均重建并重新核准。文件摘要只能证明字节一致。
2. 下列 HASH 用独立保存的摘要替换。第一条校验清单及来源，第二条复核已装目录中所选包。两者均不执行供稿。校验时保留站点声明和程序原件。

       python -I -B demos/galaxyinternet/playset/verify.py out/both HASH
       python -I -B demos/galaxyinternet/playset/verify.py out/both HASH --installed PRIVATE/mod

3. 仅由可信启动器按玩家批准的条目使用固定 Python 解释器和独立参数，替换 {mailbox} 为本局新建的私有信箱绝对路径。沿用[主站的日志与信箱布局](../base/README.md)。每个程序单独持有标准输入，退出时关闭。撤掉一家后停止其供稿、撤掉其包和旧目录，再使用新配置冷启动。
4. 纯离线自测可运行下行。测试用临时夹具，不运行作者程序。

       python -I -B demos/galaxyinternet/playset/test_build.py out/gi -v
