# MIS Line · Windows 10/11 x64

这是独立工具。R30 玩家包不含 `mis-line.exe`，也无需在作品中请求同名能力。需要自行构建时，在 VS 2022 x64 开发者命令提示符中从仓库根执行。编译只生成本地文件，启动并点“生成”才会写入用户的 Mod 目录。

~~~bat
if not exist out\examples mkdir out\examples
rc /nologo /fo out\examples\line.res tools\line.rc
cl /nologo /std:c++20 /EHsc /utf-8 /O2 /MT /DUNICODE /D_UNICODE /DNOMINMAX /DWIN32_LEAN_AND_MEAN tools\line.cpp out\examples\line.res /Foout\examples\line.obj /Feout\examples\mis-line.exe /link /SUBSYSTEM:WINDOWS user32.lib bcrypt.lib normaliz.lib shell32.lib ole32.lib uuid.lib
~~~

1. 退出游戏。每位玩家双击 mis-line.exe，输入约定的分组口令，点“生成”，互相核对 8 位指纹。工具会去掉首尾空白，统一全半角，区分大小写。口令以掩码显示，工具不保存原文。
2. 首次生成后打开或重启群星启动器，把本地 Mod **MIS Line** 加入当前播放集并启用。大家还需使用相同的游戏版本和其他影响校验码的 Mod。原版玩家无需安装 MIS 或额外运行库。
3. 换口令时重新生成即可，只更新文档目录下 Paradox Interactive/Stellaris/mod/mis-line/common/mis/line.txt。要退出分组，在启动器停用 MIS Line。

此 Mod 会改变游戏校验码。4.6.2 实测菜单显示 9281 与 6237 时入房被拒，现有记录没有显示大厅比对完整值还是只比菜单四位。八位指纹只供队友核对，不能保证身份或唯一性。请勿使用账户密码。
