<!-- SPDX-License-Identifier: MIT -->
# 两位作者各交一份舰队故事

用 Python 3.11 和 PowerShell。从仓库根记录路径。这里用两个空目录模拟两位独立作者。只运行可信仓库的工具，不运行投稿附带的工具。

~~~powershell
$repo = (Get-Location).Path
$demo = "$repo/plugins/lua/examples/fleet-story"
$packs = "$repo/plugins/lua/examples/fleet-packs"
New-Item -ItemType Directory alice,bob -ErrorAction Stop
~~~

## 甲在晴礁测深

~~~powershell
Push-Location alice
@("-- @action sunreef_sound","if fleet:test(rules.trigger) then","    fleet:run(rules.effect)","end") | Set-Content sunreef.lua -Encoding utf8
python -B "$demo/story.py" --submit sunreef.lua send
Pop-Location
~~~

## 乙遇雾暂缓

~~~powershell
Push-Location bob
@("-- @action fogbank_wait","local visible = fleet:test(rules.trigger)","local fog = true","if visible and not fog then","    fleet:run(rules.effect)","end") | Set-Content fogbank.lua -Encoding utf8
python -B "$demo/story.py" --submit fogbank.lua send
Pop-Location
~~~

各交完整 send 目录，保留原字节。里面有归一化的源文件、pending.json 和一个同名 Mod 目录。只有 Mod 目录会进游戏。无需复制 Hello、DLL、描述符或填写 JSON。

文件名遵循 [命名规则](README.md)。省略首行指令时动作默认为文件名加 _survey。上例把 fogbank_survey 改成 fogbank_wait，事件调用、后备效果、Lua 返回表和待审声明同步改变。动作是小写字母开头的 1 至 63 位小写字母、数字或下划线，不能与其他词重名。条件和效果由文件名生成。正文是同步回调的函数体。把乙的 fog 改成 false 即可恢复制图，重新生成到 send2 并重新审核。禁止外部输入进入模拟。

## 装配者逐包审核

将投稿固定在只读位置。以下命令在仓库根执行。检查脚本用同版本模板重建内容，比对全部文件并输出七字段与本次摘要。它不执行 Lua，也不能替代人工审核。核对源文件、mis/main.lua、事件、条件、效果和声明的对应关系，检查意外行为和全局重名。

~~~powershell
python -B "$demo/review.py" alice/send
Get-ChildItem alice/send -Recurse -File | ForEach-Object { Get-Content $_.FullName -Encoding utf8 }
python -B "$demo/review.py" bob/send
Get-ChildItem bob/send -Recurse -File | ForEach-Object { Get-Content $_.FullName -Encoding utf8 }
~~~

在装配者独占写入的新目录中保存核准副本。每份决定独立作出，仅对同意的投稿执行该行，输入刚审完的完整摘要。工具复查内容，只写对应 Mod 和旁置七字段 JSON，不覆盖已批准版本。摘要标识审核内容，权限由装配者控制目录保证。不要用待审文件调用发布器，也不要自动转送摘要。

~~~powershell
python -B "$demo/review.py" alice/send --approve (Read-Host "批准晴礁，输入审核摘要") --to reviewed
python -B "$demo/review.py" bob/send --approve (Read-Host "批准雾岸，输入审核摘要") --to reviewed
~~~

## 组合或撤下一份

沿用 [多包发布器](../fleet-packs/delivery/PUBLISHERS.md)。先让 $trusted 指向装配者的干净 base.json 和已核准 mis_lua.dll 所在目录。用三个不同的新输出展示双包与任一单包。每条命令仅需所列的已核准文件。

~~~powershell
$pub = "$packs/delivery/publish.py"
$inputs = @("$repo/tools/register_mod.py", "$trusted/base.json", "$trusted/mis_lua.dll")
$one = @("--pack", "reviewed/sunreef.json", "reviewed/sunreef")
$two = @("--pack", "reviewed/fogbank.json", "reviewed/fogbank")
python -B $pub @inputs both @one @two
python -B $pub @inputs clear @one
python -B $pub @inputs mist @two
~~~

用原 stage.install 生成隔离用户目录，目标均须全新。装配与启动之间保持核准副本只读。

~~~powershell
python -B -c "from pathlib import Path as P; import sys; sys.path.insert(0,sys.argv[1]); from stage import install; install(P('reviewed'),P('user-both').absolute(),['sunreef','fogbank']); install(P('reviewed'),P('user-clear').absolute(),['sunreef']); install(P('reviewed'),P('user-mist').absolute(),['fogbank'])" $packs
~~~

使用配套的多包宿主，保持单机保护。每次只装对应输出的配置和 DLL 副本，冷启动并读同一份未触发单人档的新副本。晴礁应有 assigned、charted、confirmed 和 sunreef_charts=1。雾岸只应有 assigned，条件通过但不请求效果，不应有 fogbank_charts。两个事件可能选中同一舰队，按各自标志核对。
