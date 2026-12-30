# 晨港值报

联机时原版不派发单人读档事件。让时间跨月，`on_monthly_pulse` 为符合条件的玩家国家启动示例。下文的延迟从触发日算起。同一存档中已触发的国家不会每月重跑。

这是单独启用的本地文字样例。需要 R30 的 `01-MIS`。[声明](dawnwatch/mis/requires.txt)已请求 `posttext`。把内层 `dawnwatch/` 作为本地 Mod 根，让外层 .mod 的 path 指向它，在官方播放集启用并重启。无需银河网或 `local-news`。外部供稿进程 [supply.py](supply.py) 留在 Mod 之外。未收到内容时保留原版文案。

## 作者写什么

在 [界面](dawnwatch/interface/dawn.gui) 的顶层放两个 instantTextBoxType，左边命名 dw_lane，右边命名 dw_wind。两个 text 本地化键提供[初始文案](dawnwatch/localisation/simp_chinese/dawn_l_simp_chinese.yml)。在 [mis/controls.txt](dawnwatch/mis/controls.txt) 写两行 UTF-8 无 BOM 文本。

```ini
dw_lane=harbor.route
dw_wind=harbor.wind
```

[事件](dawnwatch/events/dawn.txt) dawnwatch.1 的“更新航道”按钮在国家作用域中执行以下两行。它先只刷新左栏，再由原生脚本重开简报。结束值班选项直接关闭。保留 [同名脚本退路](dawnwatch/common/scripted_effects/refresh.txt)。

```pdx
mis_refresh_text = { channel = "harbor.route" }
country_event = { id = dawnwatch.1 }
```

供稿人编辑 [supply.py](supply.py) 中的 feeds。每项是一段演示等待秒数和轮换的两行文案。要将航道换成 port.arrivals，请同时改控件声明右侧、按钮的 channel 和 feeds 字典键。控件名用 ASCII 字母、数字或下划线，需与 GUI 同名。插件不设固定名称长度。本例的 Python 程序只读 256 字节以内的请求，频道限 1 到 48 位小写 ASCII 字母、数字、点、短横线或下划线。每次供应两行纯文字，第二行会追加两个空格和六位标记，排版时预留空间。文字规则见 [Posttext](../posttext/README.md)。后端只提供显示文本，脚本负责所有选项和跳转。

## 启动供稿

将 `SESSION_GAME` 设为隔离测试实例中游戏程序所在目录。先为本场准备私有空目录 `mis/mailbox`。本例只识别上述两个频道，遇到其他请求可能退出，请勿与其他供稿作品混跑。在仓库根用 PowerShell 和 Python 3 执行。

~~~powershell
python -B -X utf8 examples/dawnwatch/supply.py "$env:SESSION_GAME/mis/mailbox"
~~~

启动游戏后检查程序旁 `mis.log` 中的 `committed posttext`。单人读档或多人首次符合条件的月度脉冲触发。右栏先到，左栏随后出现。点更新航道，等待期间保留前一份通告，回包后只有左栏改变。退出后停止供稿进程。每场用新目录。宿主负责作品来源核对、原生事件窗身份、切页撤回和本地受众核验。作者换站不重编 DLL。
