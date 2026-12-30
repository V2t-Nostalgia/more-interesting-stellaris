# 用同一事件收下一封信

R30 没有提供 notice 插件和配套的图文信件服务。这里可以离线编译、生成作品和检查原版退路。动态版另需[装配条件](#装配条件)中的测试宿主。随包 `posttext` 使用另一种协议，不能代替 notice。

这里的 Mod 决定故事走向。外部程序只提供一段正文和一张 RGBA 图。港湾快讯采用 16×12。每次开窗各自申请一封。程序和 DLL 都不接收选项编号。

先试[灯塔值班室](first_letter/README.md)，只换文字和像素图就能生成一封带原版奖励选项的信。

## 独立作品

若要单独带走工具，在仓库根新建 `out/kit/`，运行 `python -B examples/mailbox/build_letter.py --export out/kit/build_letter.py`，再把 `wind_archive/` 复制到该目录。按 [作者说明](AUTHOR.md) 生成独立 Mod。导出后可移走旧示例。具名声明增加第三行 name，原两行及下列旧例仍可使用。

## 作者改哪里

1. 在 mod/mis/mailbox.txt 写一次声明。第一行 channel=harbor_news，第二行 picture=GFX_harbor40。UTF-8 无 BOM。频道允许 1 到 48 个小写字母、数字、下划线或短横线。改频道只改第一行，例如 deep_orbit。示例后端按请求里的频道选择标题前缀。
2. 换图键时，同步改第二行、mod/interface/m23story.gfx 的 name、mod/events/story.txt 的 picture。保留原版静态底图。配套的内部实机提供方只接受已核准专图，以 GFX_ 开头，后接一个或多个 ASCII 字母、数字或下划线。沿用信箱声明格式，图键含前缀最多 63 个字符，整份 mis/mailbox.txt 含换行最多 160 个 UTF-8 字节，更换图键或国家事件时将二者一同交装配方核准。不要覆盖公共贴图。
3. 在 mod/events/story.txt 中，选项一隔天再次排入同一事件。选项二只记录结束。可在第一项增加自己的原版条件。启动事件每国仅排一次，测试存档无需改动。标题、两个选项和未收信时的文字在简体中文翻译中。
4. 修改 responder.py 里的 generate 可以替换内容。保留紧凑 UTF-8 JSON 的字段顺序、请求号和频道。width 与 height 为无前导零的正十进制整数，rgba 按行排列，每像素 8 个小写十六进制字符。含末尾 LF 的完整回包最多 4096 字节。正文不超过 384 字节，使用无格式普通文字。拒绝转义、控制字符和脚本占位符。应答中没有指令或脚本字段。

## 单独编译和运行

在 VS 2022 x64 开发者命令提示符从仓库根运行。

~~~bat
if not exist out\examples mkdir out\examples
cl /nologo /std:c++20 /EHsc /utf-8 /O2 /LD /Icore\include examples\mailbox\notice.cpp bcrypt.lib /Foout\examples\notice.obj /Feout\examples\notice.dll /link /IMPLIB:out\examples\notice.lib
~~~

[两行声明的词表](notice.dll.words)适用于基础例和第一封信。具名信件会改变登记名，见[具名说明](AUTHOR.md)。接入自备宿主时使用它提供的实际能力名，按[登记步骤](../../docs/L3.md#registration)使用匹配的词表。

仅当已具备下述服务时，在 PowerShell 中把 `SESSION_GAME` 设为隔离实例的程序目录。先准备本场私有空信箱，在仓库根运行，改过频道也要同步改参数。

~~~powershell
python -B -X utf8 examples/mailbox/responder.py "$env:SESSION_GAME/mis/mailbox" --channel=harbor_news
~~~

每封由插件生成随机请求号，写完才发布 .request。应答程序收到后生成内容，写完才发布同名 .sent。留存两份文件供核对，结束游戏后用 Ctrl+C 停止服务。下一局用新目录。勿与不可信进程共享目录，随机号仅供关联。

## 装配条件

独立编译依赖 SDK 头 mis/mis.h 和系统库。运行需要同一受检宿主提供声明读取、世界生命周期、帧、文字、媒体，并在唯一有效页面打开和撤回时分别同步调用 notice_begin 和 notice_retire。两者是本示例的配套入口，未新增 SDK 槽。仅有默认五项或只有脚本标记都不会发信。宿主须保留模块直至异步工作结束。缺失提供方时保留原版文字、静态图和两个选项。此目录不含游戏加载器、授权、系统配置或实验记录器。
