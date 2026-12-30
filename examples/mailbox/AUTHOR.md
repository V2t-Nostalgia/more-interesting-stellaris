# 用自己的 Mod 发一封图文信

联机时原版不派发单人读档事件。让时间跨月，`on_monthly_pulse` 为符合条件的玩家国家启动示例。下文的延迟从触发日算起。生成器按月调用入口，作者在 story.txt 中按国家记录待处理和已归档状态，避免重复排窗。

R30 不含 notice 与具名信箱服务。可用 Python 3 从仓库根离线生成下列作品，检查 `out/wind/mod/` 和原版退路。目标目录应尚不存在。动态版另需[配套测试宿主](README.md#装配条件)。

~~~bat
python -B -X utf8 examples/mailbox/build_letter.py examples/mailbox/wind_archive out/wind
~~~

## 换作品只改两个文件

* letter.json 里 name 是本作唯一的小写 ASCII 标识，以字母开头，可含数字和下划线。它同时命名 Mod、事件命名空间、文字函数和静态退路。channel 是专用频道，使用 1 至 48 个小写字母、数字、下划线或短横线。picture 是本事件专用图键，以 GFX_ 开头，后接一个或多个 ASCII 字母、数字或下划线。沿用信箱声明格式，图键含前缀最多 63 个字符，整份 mis/mailbox.txt 含换行最多 160 个 UTF-8 字节。texture 引用已安装的游戏 DDS，若用自绘静图，将有权分发的文件按该相对路径随 Mod 提供。entry 对应读档入口事件编号。
* title、paper、options 是原版标题、无回件时的正文和选项文案。body 是收到的正文。stamp 每行等宽，colors 把每个字符映射到小写六位 RGB。示例为 22×11。沿用单行纯文本、动态正文 UTF-8 最多 384 字节，整封回件含换行最多 4096 字节。生成器校验声明和回件大小。
* story.txt 是作者的原生脚本。@NAME@ 和 @PICTURE@ 会展开。读档入口 .3 在玩家国家安排 .41，第一项归档并设置本国标记，第二项留待下次单人读档或多人跨月。可改事件号、条件、选项和效果，保持入口与 entry 一致，选项键与 options 对应。使用玩家国家事件、自己的 .body 和专图。效果只写在脚本中。生成器不检查游戏脚本语义。

## 沿用自己的图键

示例直接填写 GFX_galaxy_internet_news。改 letter.json 的 picture 即可，story.txt 用 @PICTURE@。生成后核对 mis/mailbox.txt 的 picture、interface 下精灵的 name、events 下国家事件的 picture 和装配方核准的图键，四处应大小写完全一致。请使用本作独占的图位，避免覆盖其他 Mod 或游戏公共资源。无需短名或别名。图键只用于本地资源定位，不计入回件正文和图像预算。

## 具名登记

[声明解析器](declaration.hpp)会用 `name` 派生两个词。基础例的 `notice.dll.words` 只适用于两行声明。以本作为例，提供方应按以下内容配套登记，改名时同步更新两行。

~~~text
page_effect wind_archive_notice country|point:string
text wind_archive_desc country|
~~~

## 运行

将输出中 mod 下的目录和同名 .mod 一起放进隔离环境的 mod 目录，仅启用这一份信箱。将作品、可见事件完整编号（本例 wind_archive.41）、图键、名称和应答程序交给装配方核准。不要自行替换受信插件。生成的 mis/mailbox.txt 三行依次是 channel、picture、name，UTF-8 无 BOM。简中本地化的 [Root.wind_archive_desc] 调用原生 scripted_loc，默认返回 wind_archive_paper。

启用动态内容时，由装配方准备当局专用的空信箱目录，在 PowerShell 中将 `SESSION_GAME` 设为隔离实例的程序目录，从仓库根在游戏启动前运行下列命令。

```powershell
python -B -X utf8 out/wind/responder.py "$env:SESSION_GAME/mis/mailbox"
```

载入正常存档，推进一天后打开事件。应答程序只为声明频道回送正文和像素，不读取按钮、不执行效果。关窗撤图。结束游戏后用 Ctrl+C 停止程序，另开进程时使用新的专用目录。无需采证工具。缺 notice 插件时，仍可读到“测风员送来了手绘的风向图，请决定是否归档。”、看到游戏静图并用同样两项完成事件。
