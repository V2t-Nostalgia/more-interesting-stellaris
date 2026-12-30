# 给现有文本框提供一份本地内容

给 Mod 增加 mis/controls.txt。每行一个顶层原生 instantTextBoxType 控件名、等号、一个内容键。例如

```
gir4_p0body=lin.departure
gir4_r0post=lin.departure
gir4_p1body=shen.watch
gir4_r1post=shen.watch
```

首页和回复页的两个林小满控件共用 lin.departure，沈上尉的两个控件共用 shen.watch。换频道时，把对应两行右侧、sample/responder.py 的 feeds 字典键以及主动刷新选项的 channel 一起改掉。字典每项包含演示延时秒数和轮换文案。沈等 0.18 秒，林等 2.65 秒。先到的先显示，各键独立轮换。实用时可把延时设为 0。

文件使用 UTF-8，可带 BOM。忽略空行、以 # 开头的整行注释、行首行尾和等号两侧的空白。控件名用 ASCII 字母、数字或下划线，频道用小写 ASCII 字母、数字、下划线、点或短横线。两者都不能为空。插件不限制文件大小、行数或名称长度，实际控件还须能由原生界面识别。坏行只跳过该行，重复控件保留第一条有效声明。程序旁的 mis.log 记录作品序号、文件名、行号和原因。

不同 Mod 可用同名控件，各自窗口读取本作品的声明。同名频道跨作品共享请求、最近一次成功的内容和刷新。首次命中时自动请求，同页多帖由宿主分别更新。首包迟到仍可显示，等待时保留旧值或原文。服务可以主动推送新版。

## 让某个选项主动刷新

把 sample/common/scripted_effects/refresh.txt 放入 Mod 的 common/scripted_effects。它提供无插件时的原版同名退路。在国家作用域的那个选项内，在原有跳转前加这一句。

```pdx
mis_refresh_text = { channel = "lin.departure" }
```

只在用户选择刷新时调用。不要写进开窗、返回或查看回复的动作。多个选项可引用同一 scripted_effect。键必须已经在本局取过，未声明或从未见过的键无动作。每次主动刷新都分配独立请求号；回包格式错误不会抹掉旧值，可再次显式刷新。外部程序无权选择下一个页面。新回复即使在旧页面撤回后到达，也只能被同世界、同键的新有效页面读取。

## 作者构建

Windows x64、MSVC、CMake、Ninja 和 nlohmann/json 头文件。将 JSON_INCLUDE 指向含 nlohmann/json.hpp 的目录。将 MIS_INCLUDE 指向安装后含 mis/mis.h 的目录。

```
cmake -S . -B out -G Ninja -DCMAKE_BUILD_TYPE=Release -DMIS_INCLUDE=C:/sdk/include -DJSON_INCLUDE=C:/vendor
cmake --build out --parallel 1
python -B -X utf8 sample/responder.py D:/PrivateSession/game/mis/mailbox
```

最后一行需要本场游戏私有的空目录，位于程序旁 mis/mailbox。单独运行只启动一个本地应答进程，多作者同局请用[按频道分配](../../demos/galaxyinternet/playset/README.md#同一目录里的信件和帖子)，退出时 Ctrl+C。sample 的 generate 是样站逻辑，换成自己的键和内容即可。每次新会话使用新目录，避免共享给其他用户。请求号用于关联和排序，不提供身份认证。

## 运行条件

宿主按作品根目录读取 mis/controls.txt，通过私有配套入口 control_load 分别交给插件。平台从已挂载的 interface/*.gui 识别自建事件窗，按作品和控件索引查询 control_name 与 control_value。窗口名归属不明确时保留原文。控件更新和撤回按窗口分别处理。退出世界取消任务并清除缓存。宿主须保留 DLL 到异步线程退出。公开 SDK 未变。默认五槽本身不能驱动该示例。

宿主可通过 `control_service` 在进入世界前绑定本地服务。首次请求或主动刷新只重试当前作品对应的离线服务。轮询和收到撤订后的自动重订不会触发服务重试。多个作品共用同一频道时，仅凭频道名的刷新无法确定作品，因而不会启动服务。

请求号仍是 32 位小写十六进制。前 16 位随机，后 16 位为本世界主线程分配的发起序号。普通供稿程序原样回传即可。连续推送时，在同一世界同一频道内比较后 16 位，只让发起较晚且成功的请求接收后续推送。新稿生效后，早先请求的迟到回包不会换回旧订阅。银河网服务启动前记录信箱已有的请求号，本局不接收这些旧请求。

请求仍为紧凑单行 UTF-8 JSON。服务写好临时文件后，改名发布为请求号加 .sent（首包）或 .latest（推送）。收到有效推送后忽略该请求迟到的首包。即使尚未收到回包，再次刷新也会发出新请求。未答的请求在较新请求成功前仍可获答。分国服务先用同一回包格式发布 .audience，lines 只含一行十进制国家号，撤订时写 retired。即使刷新回件还没读，换国撤订也会清空旧稿并重新订阅。mis 的实际目录须在游戏目录内，信箱的实际目录须在 mis 内，回包文件不能是重解析点。

回包是一个 UTF-8 JSON 对象，可缩进、调整字段顺序或省略末尾换行。只用以下四个字段，request_id 和 channel 必须与请求一致。

~~~json
{
  "type": "mis.text.response",
  "request_id": "0123456789abcdef0123456789abcdef",
  "channel": "lin.departure",
  "lines": ["第一行", "第二行"]
}
~~~

lines 提供一或两行普通文字。插件不限制回包和单行字节数。供稿端可能另有限制，例如 sample/responder.py 只读 256 字节以内的请求，sample 下两个 Python 示例只认 48 字符以内的频道，publish.py 只发每行 192 字节以内的文字。解码后拒绝空串、纯空格、ASCII 控制字符、反斜杠、方括号、花括号、美元符号、竖线和 §。外部程序不决定原生选择、剧情与数值。本例没有图片要求，也不持久化正文到存档。
