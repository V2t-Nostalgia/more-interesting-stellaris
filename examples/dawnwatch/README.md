# 晨港值报

这是单独启用的本地文字样例。只装 dawnwatch 目录，供稿进程 supply.py 放在 Mod 之外。没有对其他站点包的依赖。示例需要能提供原生文本控件刷新和受检资源的宿主，使用 posttext.dll。仅安装默认五槽时仍使用预写文案。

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

供稿人编辑 [supply.py](supply.py) 中的 feeds。每项是一段演示等待秒数和轮换的两行文案。要将航道换成 port.arrivals，请同时改控件声明右侧、按钮的 channel 和 feeds 字典键。控件名限制 1 到 15 位 ASCII 字母、数字或下划线。频道名限 1 到 48 位小写字母、数字、点、短横线或下划线。每行纯文字不超过 192 字节，第二行给演示标记留 8 字节。不要添加格式指令。后端只提供显示文本，脚本负责所有选项和跳转。

## 提供方做什么

先审查 Mod 内容。由装配方用仓库的 Python 工具从已批准的对应版本资料生成新登记。输出目录事先创建，放在 Mod 外。示意命令从仓库根执行。

```powershell
python -B tools/register_mod.py approved/base.json staging/mod/dawnwatch reviewed/profile.json
```

装配方按原受检路径部署生成的资料，单独确认插件批准和运行环境。只启用对应描述文件，不混装其他包。任何 Mod 文件改动后都重新登记、冷启动。文件摘要不能证明作者身份。不要把已批准资料、游戏文件或本地路径放入 Mod。

给本次游戏建立私有空信箱目录。在外部启动一个 Python 3 进程，参数是该实例程序目录下的 mis/mailbox。演示命令使用环境变量代入本场目录。

```powershell
python -B -X utf8 supply.py "$env:SESSION_GAME/mis/mailbox"
```

单机读取种档后由 on_single_player_save_game_load 触发。右栏先到，左栏随后出现。点更新航道，等待期间保留前一份通告，回包后只有左栏改变。退出后停止供稿进程。每场用新目录。宿主负责已登记文件核对、原生事件窗身份、切页撤回和单机限制。作者换站不重编 DLL。
