<!-- SPDX-License-Identifier: MPL-2.0 -->
# Windows 入口的装配

> 此目录是早期独立启动器的构建示例。当前玩家包使用 MIS-Setup.exe 和 Steam 官方启动器。[当前源码与构建入口](../../docs/SOURCE.md)

玩家将完整的包解压到可写位置，登录 Steam，关闭已有的群星进程，双击包根 Start.exe。程序根据本机 Steam 清单定位。无唯一结果时选择库中实际的 stellaris.exe。选择文件仍会核对受支持版本的文件摘要。请保留同级 data。直接使用包内新会话目录，无需预留或更改盘符。运行时不要移动包或改动内容。退出游戏后等启动器结束即可。

## 给装配者

需要 Windows x64、Visual Studio 2022 的 C++ 桌面组件和 Windows SDK、nlohmann/json 头文件、Windows Python 3.11 或更新版本。玩家无需安装这些构建工具。入口不链接任何作品插件或宿主导入库。只在受信任的装配环境封包。先校验发行方的运行库、插件、声明及作品原件。

在此目录下编译。JSON_INCLUDE 是包含 nlohmann 子目录的路径。非 Community 版本可将 VCVARS 指向相应 vcvars64.bat。

~~~bat
set "JSON_INCLUDE=D:\deps\include"
call build.cmd
python -B assemble.py launcher.exe reviewed.json sources.json "D:\output\package"
~~~

目标目录须尚不存在。新作品只提供两份装配数据和被引用的文件。清单均为 UTF-8 JSON。

* reviewed.json 的 root 是经核准的游戏根文件名到 SHA-256 小写十六进制的映射，包含 stellaris.exe。assets 为配套版本需要的原游戏一级资源目录名数组。两项由对应版本的受检装配提供。
* payload 为 data 下的相对目的文件名到已核准 SHA-256 的映射。使用正斜线，从 game/ 或 userdir/ 起算。包含游戏目录的代理、宿主、插件、声明与配置，以及新用户目录的设置、Mod、外部描述与 dlc_load.json。保存文件和续档指令不参与装配。不要混装不同宿主的依赖。
* sources.json 的键与 payload 完全一致，值是该文件在装配机上的来源，按 sources.json 的父目录解析。作者目录、另行提供的运行库和装配方生成的启用文件可以分开放。没有扫描目录自动授权的步骤。
* 已有完整 data 时也可调用 python -B seal.py launcher.exe 包根 reviewed.json。它逐件核对后写出嵌入清单的 Start.exe。封包只改模板副本的资源，不能代替发行审核或签名。

交给玩家的是 Start.exe 和 data 两项。清单、Python、编译环境和游戏本体无需随包提供。首次运行不需要预建目录。每次启动会在包内 sessions 新建隔离目录，保留该次用户数据，不会自动接续个人档。每场有独立的游戏根文件副本，请留足磁盘空间。游戏大资源目录只在本场挂接。正常退出会移除该场挂接，释放互斥。启动日志在包根 start-进程号.log。路径报错时检查可写性、文件完整性，切勿删除别人的锁。联机各端使用同一组模拟内容。
