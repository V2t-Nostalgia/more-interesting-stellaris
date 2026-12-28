# 给「发现网站」加一站

原三站仍在第一页。新增站点按传入顺序各有一页，复用目录横图、侧栏和原生按钮。所有页面在装配时生成，无需网页组件、外部服务或新的脚本词。

## 试装星穹果园

在仓库根目录使用 Python 3.11+，选择尚不存在的输出目录。第一步由基础包维护者执行一次，以后保留这四份 ZIP。

    python -B demos/galaxyinternet/base/pack.py out/gi
    python -B demos/galaxyinternet/directory/assemble.py out/gi/galaxyinternet.zip out/extra demos/galaxyinternet/directory/example/orchard
    python -B demos/galaxyinternet/directory/test_directory.py out/gi/galaxyinternet.zip

1. 将 out/gi 的四包和 out/extra 的两包解到隔离用户目录 mod/。每包应有一份外置 .mod 和一个同名文件夹。依次启用 galaxyinternet、northpost、starletter、tideport、orchard、giindex。只保留一份 giindex。若经宿主启动，要重新登记整个播放集的顺序、描述符和各包的文件摘要，不能往已冻结的玩家包直接塞文件。
2. 群星 4.6.2、简中、1280×720、界面比例 1.0。读入有母星的人类存档，联机时由本国行星决议「打开银河网」进入，在首页点「发现网站」→「下一页」→「进入星穹果园」。左上角箭头回到果园的目录页，点「上一页」回到原三站。目录和示例文章可纯原版浏览。动态正文另见[基础包说明](../base/README.md)。
3. 退出游戏，禁用 orchard 和 giindex，保留四个原包，重新登记并冷启动。第一页不再显示「下一页」。有多个新增站时，仅去掉不再启用的输入，按原命令在新目录重建，用新 giindex 替换旧目录包。其余站点包无需替换。不给站点参数时输出空目录，表示不再启用任何增装包。

## 站主交什么

普通独立 Mod、同级外置描述符，以及 Mod 根的 [site.json](example/orchard/site.json)。目录只需要三个字段。

    {"name":"星穹果园","image":"GFX_gir4_media3","entry":"orchard.1"}

- name 为菜单名，1 至 8 个汉字、字母、数字或间隔符。按钮自动加「进入」。image 填游戏已加载的 800×252 精灵名。果园复用[基础包自绘插画](../base/ART.md)，也可在本站声明自己的图。
- entry 指向[本站国家事件](example/orchard/events/orchard.txt)。文件夹名用小写字母开头，后接小写字母、数字或下划线，总长不超过 32，命名空间与文件夹相同。事件号为正整数。站名和图决定目录预览，正文与站内页面仍归作者。
- 复制 example 时，统一替换 orchard、ORCHARD、描述符站名及本地化文本。在事件的第二个选项位置独占一行写 inline_script = gi/return_orchard，后缀为自己的文件夹名，生成器会写入当前页目标。页底「发现网站」始终去 gir4.7。勿在站内提供 common/inline_scripts/gi/。示例依赖配套目录包，须一起启停。

## 装配者检查

在最后一个参数后继续列出其他站点的文件夹，不能重复。每个输入为审核过的干净 Mod 目录，只放 .mod、.txt、.gfx、.gui、.dds、.yml 和 site.json。打包会排除 site.json。核对精灵、事件、本地化和命名空间是否存在且唯一。工具不执行站点脚本，不验证全部游戏语法。分发时保留 MIT 许可。

一次升级给基础包 28 个目录事件各加 gi/more，默认选项隐藏。giindex 只覆盖这个入口，按本版 gir4.7 和 gir4_sites_prev 模板生成原生事件、界面、简中名称和返回脚本。更改基础包布局后请重新核对模板和按钮位置。原三家保留兼容入口，增装站无需认领槽号。
