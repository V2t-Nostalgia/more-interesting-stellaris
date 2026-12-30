MIS Alpha  |  Windows x64 · Steam Stellaris 4.6.2
Alpha 预发行版，请先备份存档。  Alpha pre-release. Back up your saves before playing.

安装与升级

1. 将整个压缩包解压到空目录。确认原版游戏能启动，然后完全退出游戏和 Paradox 启动器。若缺少 Microsoft Visual C++ x64 运行库，可用 Prerequisites 下的 vc_redist.x64.exe 安装或修复。保留已有的较新版本。无需另装 Python。
2. 运行 MIS-Setup.exe，核对游戏目录。需要更改时点「选择游戏…」，选中 Steam 库里的 stellaris.exe。「用户目录」留空时使用系统文档下的 Paradox Interactive/Stellaris。若使用 -userdir，请填相同的绝对路径。安装器不会读取 Steam 启动参数。
3. 点「安装或升级…」，先选 01-MIS。完成后再次点击，逐个选择想玩的作品。选到能直接看到 game 或 documents 的那一层。升级时重装对应分件，始终使用相同的游戏目录和用户目录。
4. 关闭安装器，从 Steam 启动，在 Paradox 启动器中将作品对应的本地 Mod 加入当前播放集并启用。退出游戏后可切换播放集。联机请保持版本、作品和顺序一致。热加入与跨星系驾驶尚未完成双机验证。

卸载与备份

先退出游戏和启动器。保留解压目录，使用同一游戏目录和用户目录。只移除一部作品时，点「卸载作品…」并选中该作品的解压目录。「卸载全部」会处理 MIS.install 记录的所有分件，保留检测到变动的文件。系统运行库会保留。
如果游戏目录已有其他程序的 d3d9.dll，安装器会将它改名保存，由 MIS 转交调用。请保留改名后的文件和 MIS.install，以便卸载时恢复原文件。若手动改过文件，请查看安装器列出的备份位置。

Install and update

1. Extract the entire ZIP into an empty folder. Check that the unmodified game starts, then close both Stellaris and the Paradox Launcher. If the Microsoft Visual C++ x64 runtime is missing, use vc_redist.x64.exe in Prerequisites to install or repair it. Keep any newer version. Python is included.
2. Open MIS-Setup.exe. Check the game folder. Use 选择游戏… to select stellaris.exe in your Steam library if needed. Leave 用户目录 blank for Paradox Interactive/Stellaris under Documents. If you use -userdir, enter its full path. Setup does not read Steam launch options.
3. Click 安装或升级… and select 01-MIS first. Repeat for each work you want. Select the folder that directly contains game or documents. To update, reinstall the corresponding parts using the same game and user folders.
4. Close Setup and launch through Steam. In the Paradox Launcher, add the local mods to your playset and enable them. Exit the game before switching playsets. For multiplayer, match versions, works and load order. Hot join and piloting between systems still need verification on two machines.

Removal and backups

Close the game and launcher first. Keep the extracted folders. Use the same game and user paths. Click 卸载作品… and select a work’s extracted folder to remove that work. Click 卸载全部 to remove all parts recorded in MIS.install. Setup keeps files it detects as changed and leaves the system runtime installed.
If another program already supplied d3d9.dll, Setup saves it under a different name and MIS forwards calls to it. Keep the renamed file and MIS.install for restoration on uninstall. Check the backup locations in Setup if you edited installed files.

许可与第三方声明  |  Licenses and notices
MIS 与 nlohmann/json 的许可见 LICENSE 和 LICENSES/。Python 许可随银河网运行库提供。Microsoft 组件适用各自的条款。
See LICENSE and LICENSES/ for MIS and nlohmann/json. Microsoft components retain their own terms. The Python license is included at
03-GalaxyInternet/game/mis/galaxyinternet/runtime/LICENSE.txt

作品指南  |  Playing the works
