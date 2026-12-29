# 给现有文本框提供一份本地内容

给 Mod 增加 mis/controls.txt。每行一个顶层原生 instantTextBoxType 控件名、等号、一个内容键。例如

```
gir4_p0body=lin.departure
gir4_r0post=lin.departure
gir4_p1body=shen.watch
gir4_r1post=shen.watch
```

首页和回复页的两个林小满控件共用 lin.departure，沈上尉的两个控件共用 shen.watch。换频道时，把对应两行右侧、sample/responder.py 的 feeds 字典键以及主动刷新选项的 channel 一起改掉。字典每项包含演示延时秒数和轮换文案。沈等 0.18 秒，林等 2.65 秒。先到的先显示，各键独立轮换。实用时可把延时设为 0。

每个键复用本局最近一次成功的结果。首次命中时自动请求，之后只响应显式刷新。同页多帖需宿主逐个核对和更新全部已声明控件。同一个 Mod 内每个控件名只声明一次。不同 Mod 可以使用同名控件，各自的窗口读取本作品的声明。相同频道仍共享本局内容。名称限定 1 到 15 位 ASCII 字母、数字和下划线。键为 1 到 48 位小写 ASCII 字母、数字、下划线、点或短横线。UTF-8 无 BOM，每个作品最多 32 行。保留原文本供未到、超时和无服务时显示。

## 让某个选项主动刷新

把 sample/common/scripted_effects/refresh.txt 放入 Mod 的 common/scripted_effects。它提供无插件时的原版同名退路。在国家作用域的那个选项内，在原有跳转前加这一句。

```pdx
mis_refresh_text = { channel = "lin.departure" }
```

只在用户选择刷新时调用。不要写进开窗、返回或查看回复的动作。多个选项可引用同一 scripted_effect。键必须已经在本局取过，未声明或从未见过的键无动作。已有请求未结束时合并重复刷新；超时或回包格式错误不会抹掉旧值，可再次显式刷新。外部程序无权选择下一个页面。新回复即使在旧页面撤回后到达，也只能被同世界、同键的新有效页面读取。

## 作者构建

Windows x64、MSVC、CMake、Ninja。将 MIS_INCLUDE 指向安装后含 mis/mis.h 的目录。

```
cmake -S . -B out -G Ninja -DCMAKE_BUILD_TYPE=Release -DMIS_INCLUDE=C:/sdk/include
cmake --build out --parallel 1
python -B -X utf8 sample/responder.py D:/PrivateSession/game/mis/mailbox
```

最后一行需要本场游戏私有的空目录，位于程序旁 mis/mailbox。单独运行只启动一个本地应答进程，多作者同局请用[按频道分配](../../demos/galaxyinternet/playset/README.md#同一目录里的信件和帖子)，退出时 Ctrl+C。sample 的 generate 是样站逻辑，换成自己的键和内容即可。每次新会话使用新目录，避免共享给其他用户。请求号只作关联，不提供身份认证。

## 运行条件

宿主按作品根目录读取 mis/controls.txt，通过私有配套入口 control_load 分别交给插件。平台从已挂载的 interface/*.gui 识别自建事件窗，按作品和控件索引查询 control_name 与 control_value。窗口名归属不明确时保留原文。控件更新和撤回按窗口分别处理。退出世界取消任务并清除缓存。宿主须保留 DLL 到异步线程退出。公开 SDK 未变。默认五槽本身不能驱动该示例。

请求和回包都是紧凑单行 UTF-8 JSON，字段顺序见 sample/responder.py。一个请求只接受一份相同请求号和键的回包，等待最多 5 秒，返回一或两行普通文字，每行最多 192 字节。不接受转义、格式指令或额外字段。外部程序不决定原生选择、剧情与数值。本例没有图片要求，也不持久化正文到存档。
