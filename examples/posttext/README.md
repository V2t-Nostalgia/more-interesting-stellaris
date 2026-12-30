# 给现有文本框提供一份本地内容

R30 的 `01-MIS` 已提供 `posttext.dll`。把[能力声明](sample/mis/requires.txt)中的 `posttext` 单独一行合入作品根的 `mis/requires.txt`，保留其他行。[sample](sample/) 只有接入片段和供稿工具，需要现有的事件窗。要从完整作品开始，请用[晨港值报](../dawnwatch/README.md)。

给 Mod 增加 [mis/controls.txt](sample/mis/controls.txt)。每行一个顶层原生 instantTextBoxType 控件名、等号、一个内容键。例如

```
gir4_p0body=lin.departure
gir4_r0post=lin.departure
gir4_p1body=shen.watch
gir4_r1post=shen.watch
```

首页和回复页的两个林小满控件共用 lin.departure，沈上尉的两个控件共用 shen.watch。换频道时，把对应两行右侧、sample/responder.py 的 feeds 字典键以及主动刷新选项的 channel 一起改掉。字典每项包含演示延时秒数和轮换文案。沈等 0.18 秒，林等 2.65 秒。先到的先显示，各键独立轮换。实用时可把延时设为 0。

文件使用 UTF-8，可带 BOM。忽略空行、以 # 开头的整行注释、行首行尾和等号两侧的空白。控件名用 ASCII 字母、数字或下划线，频道用小写 ASCII 字母、数字、下划线、点或短横线。两者都不能为空。解析器没有固定字节、行数或名称长度配额，仍受内存与原生控件识别条件约束。坏行只跳过该行，重复控件保留第一条有效声明。程序旁的 mis.log 记录作品序号、文件名、行号和原因。

不同 Mod 可用同名控件，各自窗口读取本作品的声明。同名频道跨作品共享请求、最近一次成功的内容和刷新。首次命中时自动请求，同页多帖由宿主分别更新。首包迟到仍可显示，等待时保留旧值或原文。服务可以主动推送新版。

## 让某个选项主动刷新

把 sample/common/scripted_effects/refresh.txt 放入 Mod 的 common/scripted_effects。它提供无插件时的原版同名退路。在国家作用域的那个选项内，在原有跳转前加这一句。

```pdx
mis_refresh_text = { channel = "lin.departure" }
```

只在用户选择刷新时调用。不要写进开窗、返回或查看回复的动作。多个选项可引用同一 scripted_effect。键必须已经在本局取过，未声明或从未见过的键无动作。每次主动刷新都分配独立请求号；回包格式错误不会抹掉旧值，可再次显式刷新。外部程序无权选择下一个页面。新回复即使在旧页面撤回后到达，也只能被同世界、同键的新有效页面读取。

## 在已有窗口试用

1. 将样例中的四个名字替换为本作 `interface/*.gui` 中实际存在的控件名，保留本地化原文。给自己的频道加作品前缀，避免与同局其他作品重名。合并 [刷新退路](sample/common/scripted_effects/refresh.txt) 时只保留一份同名定义。
2. 在官方播放集中启用作品并重新启动。检查程序旁的 `mis.log` 是否有 `committed posttext`。普通文字作品只请求 `posttext`。银河网的分国新闻另需 `03-GalaxyInternet` 和同一作品中的 `local-news`。
3. 样例供稿程序需要 Python 3。将 `SESSION_GAME` 设为隔离测试实例中游戏程序所在目录，先为本次测试准备私有空目录 `mis/mailbox`。从仓库根在 PowerShell 中运行，等进程启动后再打开页面。

~~~powershell
python -B -X utf8 examples/posttext/sample/responder.py "$env:SESSION_GAME/mis/mailbox" --channel=lin.departure --channel=shen.watch
~~~

每个 `--channel` 对应一个供稿键。换键时同步更新参数和字典。只给本程序分配它负责的频道，避免重复应答。控制台会打印请求号、频道和正文。首次打开时先看沈的文字，稍后看林的文字，再单独刷新一条。退出后用 Ctrl+C 停止供稿，下一场使用新的私有目录。请求号用于关联和排序，不能证明身份。

## 可选的源码构建

制作文字作品无需重编插件。运行件按仓库根的 `tools\build-windows.cmd` 构建，产物为 `out/bin/posttext.dll`。只检查本插件时，在 VS 2022 x64 开发者命令提示符从仓库根执行。保留 `core/resources.h` 的相对路径，使用仓库内的 nlohmann/json 3.12.0。

~~~bat
if not exist out\examples mkdir out\examples
cl /nologo /std:c++20 /EHsc /utf-8 /MD /W4 /WX /O2 /LD /Icore\include /Ithird_party\json\include examples\posttext\posttext.cpp bcrypt.lib /Foout\examples\posttext.obj /Feout\examples\posttext.dll /link /IMPLIB:out\examples\posttext.lib
~~~

离线产物仅供检查。发行插件的[词表](posttext.dll.words)使用 `world_effect mis_refresh_text country|channel:string`，随受信安装提供。

需要离线验证声明合并时，见[多作品动态文字](MERGE.md)。[PageText](../../core/text/page_text.hpp) 按实际控件数分配缓存。用 x64 MSVC 从仓库根运行[页面测试](page_test.cpp)。测试启用第 33 个控件，连续四次读取两份文案，首次显示和内容改变时各写一次。页面撤回后不再读写。测试还覆盖多页面隔离、重入和写入失败后的重试。

~~~bat
if not exist out\examples mkdir out\examples
cl /nologo /std:c++20 /EHsc /utf-8 /UNDEBUG /Icore\include examples\posttext\page_test.cpp /Foout\examples\page_test.obj /Feout\examples\page_test.exe
out\examples\page_test.exe
~~~

## 运行条件

宿主按作品根目录读取 mis/controls.txt，通过私有配套入口 control_load 分别交给插件。平台从已挂载的 interface/*.gui 识别自建事件窗，按作品和控件索引查询 control_name 与 control_value。窗口名归属不明确时保留原文。控件更新和撤回按窗口分别处理。退出世界取消任务并清除缓存。宿主须保留 DLL 到异步线程退出。公开 SDK 未变。默认五槽本身不能驱动该示例。

宿主可通过 `control_service` 在进入世界前绑定本地服务。首次请求或主动刷新只重试当前作品对应的离线服务。轮询和收到撤订后的自动重订不会触发服务重试。多个作品共用同一频道时，仅凭频道名的刷新无法确定作品，因而不会启动服务。

请求号仍是 32 位小写十六进制。前 16 位随机，后 16 位为本世界主线程分配的发起序号。普通供稿程序原样回传即可。连续推送时，在同一世界同一频道内比较后 16 位，只让发起较晚且成功的请求接收后续推送。新稿生效后，早先请求的迟到回包不会换回旧订阅。银河网服务启动前记录信箱已有的请求号，本局不接收这些旧请求。

请求写入 `<request_id>.request`。样例程序逐字节核对紧凑单行 UTF-8 JSON，字段顺序如下，末尾必须有一个 LF。

~~~json
{"type":"mis.text.request","request_id":"0123456789abcdef0123456789abcdef","channel":"lin.departure"}
~~~

服务写好临时文件后，改名发布为请求号加 .sent（首包）或 .latest（推送）。收到有效推送后忽略该请求迟到的首包。即使尚未收到回包，再次刷新也会发出新请求。未答的请求在较新请求成功前仍可获答。分国服务先用同一回包格式发布 .audience，lines 只含一行十进制国家号，撤订时写 retired。即使刷新回件还没读，换国撤订也会清空旧稿并重新订阅。mis 的实际目录须在游戏目录内，信箱的实际目录须在 mis 内，回包文件不能是重解析点。

回包是一个 UTF-8 JSON 对象，可缩进、调整字段顺序或省略末尾换行。只用以下四个字段，request_id 和 channel 必须与请求一致。

~~~json
{
  "type": "mis.text.response",
  "request_id": "0123456789abcdef0123456789abcdef",
  "channel": "lin.departure",
  "lines": ["第一行", "第二行"]
}
~~~

lines 提供一或两行普通文字。插件没有固定的回包或单行字节配额。供稿端可能另有限制，例如 sample/responder.py 只读 256 字节以内的请求，sample 下两个 Python 示例只认 48 字符以内的频道，publish.py 只发每行 192 字节以内的文字。解码后拒绝空串、纯空格、ASCII 控制字符、反斜杠、方括号、花括号、美元符号、竖线和 §。外部程序不决定原生选择、剧情与数值。本例没有图片要求，也不持久化正文到存档。
