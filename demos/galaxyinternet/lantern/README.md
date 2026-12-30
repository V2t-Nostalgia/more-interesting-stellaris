# 夜航灯塔 · 给第一次建站的作者

> 本文记录独立示例的制作流程。使用现有能力的普通 Mod 由官方播放集启用，无需重新登记。发行分件的维护流程见[打包说明](../../../docs/PACKAGE.md)。

普通播放集请读[独立网站](../playset/ORDINARY.md)。直接安装或编辑网站目录即可，停用后无需重新生成主站。

## 旧版联合目录装配参考

读者在「发现网站」里打开失物招领，读完茶壶的故事，点「查看回音」。作者负责这两页。目录负责进入、返回、浏览历史和网站收藏。

## 先跑通一本小刊物

在仓库根用 Python 3.11+、新输出目录。第一行产出静图底座，已有同版底座可跳过。第二行在作品目录写一个可以带走的普通 Mod。第三行只生成装配计划。

~~~powershell
python -B demos/galaxyinternet/base/pack.py out/gi
python -IB demos/galaxyinternet/lantern/edition.py static works/light
python -IB demos/galaxyinternet/playset/build.py --static out/gi out/read northpost starletter tideport works/light orchard
~~~

打开 works/light/mod/lantern/localisation/simp_chinese/lantern_l_simp_chinese.yml，修改 lantern_text 和 lantern_note，保留 UTF-8 BOM。改稿后用新输出名重跑第三行。也可直接把本目录作为 works/light 参数。向装配者交作品目录，不用交主站。

装配者按 [playset 说明](../playset/README.md) 审阅 sources.json、review.json 与脚本。上例的加载顺序是四个底座包、lantern、orchard、giindex。取 out/gi 的四份 ZIP 和 out/read/packages 的三份 ZIP，展开到同一隔离用户目录的 mod 下，外置 .mod 与同名目录并列，按 dlc_load.json 启用。每场只装一个目录包。媒体底座用 --media 和自己最终成品重新生成。带正文服务的整包须由受信单机宿主核对资源并经玩家批准启动，不能只换 ZIP。装配命令不启动任何程序。纯静态灯塔可独立阅读，无模型要求。

在简中单机里用本国星球决议「打开银河网」，点发现网站 → 下一页 → 进入夜航灯塔 → 查看回音。收藏网站后从「网站收藏」点站名。再去首页 → 发现网站 → 浏览历史 → 夜航灯塔。左上箭头回本站目录页。要撤站，删掉第三行的 works/light 参数，重新装配、审核、替换整套计划，停用旧目录和旧站。

## 换成自己的站

| 要改的内容 | 在作品里找 |
|---|---|
| 身份与名字 | mod/lantern.mod、mod/lantern/descriptor.mod、[site.json](mod/lantern/site.json)。将 lantern 统一换成独有小写键，包括文件名、事件命名空间、返回脚本后缀和本地化键。改显示名后保持两个描述符一致。 |
| 封面和版式 | [lantern.gui](mod/lantern/interface/lantern.gui) 的 lantern_page 与 lantern_letter。图来自[底座](../base/ART.md)的 GFX_gir4_media4。自绘时用本站 .gfx 声明独有精灵，同时改 site.json 的 image 和站内 spriteType。标题和署名可调位置。 |
| 阅读动作 | [lantern.txt](mod/lantern/events/lantern.txt) 的 lantern.1 为门面，lantern.2 为回信。每页第二个选项处保留整行 inline_script = gi/return_lantern，留出左栏发现下方和底行第二格。业务按钮用底行第一格。 |
| 公共记录 | [目录生成器](../directory/assemble.py) 以站键识别扩展站。试验版用原生按钮写本国存档标志，按装配顺序分页，每站一次。收藏与历史各自独立，重访打开门面。卸载隐藏入口，不清存档标志。与基础站预置剪报分开。 |

## 只换回信来源

将第二行 static 改为下表的一项，另取空作品路径和计划路径。四个版本共用同一站键，每次选一个。详见 [edition.py](edition.py)。

| 参数 | 作者接线 | 读者看到什么 |
|---|---|---|
| static | 简中本地化正文及第二页 | 原帖和固定回信 |
| policy | 回音按钮的原版 trigger 读本国 has_policy_flag = first_contact_cautious | 本国已有谨慎首次接触协议时开放回音。无改政策动作 |
| peer | mis/controls.txt 绑定 lantern_note=lantern.letters。改作品根 responder.py 的 BULLETINS。玩家核准后按清单启动，复用 [星港信箱](../tideport/responder.py) | 打开读者来信，点顶部圆箭头。先读领航员来信，再点读归还消息 |
| news | 回信框沿用 gir4_newstext，取稿词用 news.contact。共用[联合供稿](../news/AUTHOR.md)，不重复声明控件或启动第二个采编者 | 读通讯社来稿。基础静图包为确定性短讯。配套采编宿主可接后台模型成稿，模型未启时仍可使用确定性内容 |

模型版从已获准的本局公开事实取稿。站点只显示成稿，不向模型递交玩家文本。由整包维护者按采编版本接一次联合程序和可选本地服务。自动到达还需匹配的发布宿主。不要把回信解释为脚本、按钮或游戏命令。

离线复查可运行 python -IB -X utf8 demos/galaxyinternet/lantern/test_lantern.py out/gi。它会只运行仓库内置样例生成的本地回信程序。分发请保留仓库 MIT 许可。
