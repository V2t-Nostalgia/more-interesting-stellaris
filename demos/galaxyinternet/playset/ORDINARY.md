# 银河网 · 独立网站

## 玩家

安装提供页面服务的版本，在官方播放集启用银河日常。有母星的人类国家开局、单人读档时自动打开首页。多人读档、中途加入或关窗后，在本国行星上使用「打开银河网」。首次接触政策变更后可以从「银河新闻」读到本国决定。标题、数值解释和居民观点来自本地模板，不接模型。关窗不影响本局的服务。

要读《夜航灯塔》，在游戏已退出时把 lantern.mod 和 lantern 文件夹放在用户 Mod 目录下。用官方启动器将它加入同一播放集，排在银河日常之后。进入「发现网站」后点「夜航灯塔」，读完可点「查看回音」，左上角返回目录。要撤下网站，在播放集停用并重新进入游戏。也可退出后移走该站与外置描述文件。既有游戏不会在运行中重新加载 Mod。

## 作者

独立示例在 ../lantern/mod。直接复制那对文件和目录即可，旧目录生成器用的 site.json 可省略。纯内容站无需 Python、插件、摘要、白名单或人工登记。只改一篇文章时编辑 localisation/simp_chinese/lantern_l_simp_chinese.yml 的 lantern_text，回信在 lantern_note。保留 UTF-8 BOM、双引号和行内的反斜杠换行。重启游戏即可，不重装主站。

创建另一家站时使用自己的目录名和外置 .mod，保持 path 指向该目录。内外描述中的名称和主站依赖保持一致。复制示例的事件、GUI 和本地化，统一替换本网站的 lantern 前缀及返回脚本名。保留 gir4 公用键。用独立命名的图键和 DDS 替换站图也无需改主站。入口只需要一个原生选项，例如下列内容放在网站自己的 common/inline_scripts/gi/featured.txt。

```
option = {
    name = lantern_enter
    custom_gui = "gir4_open_272_593_11"
    hidden_effect = { country_event = { id = lantern.1 } }
}
```

主站只引用固定的原生位置，不知道站名。引擎根据启用顺序选用同路径的脚本，未启用时回到主站的隐藏选项。站内的 gi/return_lantern 以 gir4.7 返回目录。这个方案保留原有版面，同位置发生冲突时后加载的站会覆盖前站，没有自动排队和无限扩容。若要同时摆放不同站，可分别选用现成位置。

| 文件名 | 选项 custom_gui |
| --- | --- |
| featured.txt | gir4_open_272_593_11 |
| second.txt | gi_site_b |
| third.txt | gi_site_c |
| more.txt | gi_more |

最后一项为短按钮。本轮游戏验证使用第一项。网站只交数据。不要向 Mod 里放脚本解释器、可执行文件或启动命令，也不要复制主站的 mis/controls.txt。灯塔复用主站导航和素材，无须额外服务。

## 分发者

自有站点可直接分发。需要压缩包时使用下列可选命令，它只读取一对 Mod 文件，不读主站内容。请使用新的输出文件名。

```
python -B demos/galaxyinternet/playset/standalone.py content demos/galaxyinternet/lantern/mod lantern.zip
```

仅主站维护者构建主站时需要 Python 3.11、Pillow、NumPy、授权中文字体和美术资产。ASSETS 下包含 portraits 的 gardener、lin、luo、qiao、shen、watch、zhou 七张 PNG，scenes 的 array、fruit、lift 三张 JPG。使用 LF 源文件。

```
python -B -X utf8 demos/galaxyinternet/playset/standalone.py reader ASSETS FONT main.zip
```

主站输出分为 documents/mod 里的普通 Mod 和 game 里的安装方组件。安装方提供可信文本插件、页面服务和运行环境。沿用 01-MIS 基础包的 game/mis/plugins/posttext.dll 和同目录的 posttext.dll.words，词表行为 `world_effect mis_refresh_text country|channel:string`。reader 不再往主站包写入第二份词表。后台直接取用本目录的 backend.py。与其配套的 local.dll 传入本机国家号、换国通知和可选的旧请求快照 `--prior`。后台不枚举客站、不接收作者程序。主站构建不读取客站，不生成联合清单。旧联合目录包与此模式占用同一组入口，切换时请停用旧目录包。

安装方还需配套同版 gi_country.dll 和 `world_effect gi_news_fact country|value:string` 词表。开站决议和站点标签提供简中、英语两套。后台从 settings.txt 选择简中或英文，读取不到语言设置时沿用中文。政策和宣战消息只从本机信箱取得。
