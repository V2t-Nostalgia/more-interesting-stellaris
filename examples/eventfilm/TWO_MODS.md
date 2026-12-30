# 同一插件读取两个 Mod

联机时原版不派发单人读档事件。让时间跨月，`on_monthly_pulse` 为符合条件的玩家国家启动示例。下文的延迟从触发日算起。同一存档中已触发的国家不会每月重跑。

[海湾来讯](README.md)的 `mod/` 是第一家。第二家用 [beacon](beacon/) 的普通事件，与 C 插件教程 Beacon 无关。两家各有自己的事件命名空间、精灵、声明文件名、影片路径和静图。互不改写。两作各带一份 `mis/requires.txt`，均向 R30 的 `01-MIS` 请求 `eventfilm`。按单片指南准备工具和两段自己有权使用的带声素材。下面假定当前目录为仓根，out 下两份作品目录和外层描述符尚不存在。

    python -B -c "from pathlib import Path; import shutil; p=Path('examples/eventfilm'); shutil.copytree(p/'mod','out/cove'); shutil.copytree(p/'beacon','out/beacon'); [shutil.copyfile(p/n,Path('out')/n) for n in ['cove.mod','beacon.mod']]"
    python -B eventfilm/import.py first.webm out/cove/mis/event_videos/buoy.mjf out/cove/gfx/event_pictures/buoy.dds --window 450 150
    python -B eventfilm/import.py second.webm out/beacon/mis/event_videos/beacon.mjf out/beacon/gfx/event_pictures/beacon.dds --window 450 150

将 `out/cove/`、`out/beacon/` 和两份同名 .mod 放到测试用户目录的 `mod/` 下。从官方播放集依次启用 cove、beacon，重启后读取两作都没触发过的存档。第一窗关闭后让游戏推进一天，第二窗打开。换片时只需更新所属包的影片和 DDS 并重启。缺播放器时显示各自的 DDS。当前示例不安排并发窗口。

第二家写 picture = GFX_beacon_return，interface/beacon.gfx 提供原图。mis/event_media/beacon.txt 指向本包的 mis/event_videos/beacon.mjf。不同包请使用不同的键和文件名。单包内部沿用原解析规则。

## 核对归属

[第一家声明](mod/mis/requires.txt)和[第二家声明](beacon/mis/requires.txt)分别留在各自的作品根下。检查外层描述符中的 path、各自图键和影片路径。不要让一作引用另一作的影片。先单独启用每家，确认画面和声音，再同开检查。普通作品无需提交摘要清单或编译宿主。
