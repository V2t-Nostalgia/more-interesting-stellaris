# 同一插件读取两个 Mod

联机时原版不派发单人读档事件。让时间跨月，`on_monthly_pulse` 为符合条件的玩家国家启动示例。下文的延迟从触发日算起。同一存档中已触发的国家不会每月重跑。

基线自带的 mod 是第一家。第二家用 [beacon](beacon/) 的普通事件。两家各有自己的事件命名空间、精灵、声明文件名、影片路径和静图。互不改写。使用宿主和同一个 eventfilm，先准备两段自己有权使用的带声素材。下面假定当前目录为仓根，工作副本 out 尚不存在。

    python -B -c "from pathlib import Path; import shutil; p=Path('examples/eventfilm'); shutil.copytree(p/'mod','out/cove'); shutil.copytree(p/'beacon','out/beacon'); [shutil.copyfile(p/n,Path('out')/n) for n in ['cove.mod','beacon.mod']]"
    python -B eventfilm/import.py first.webm out/cove/mis/event_videos/buoy.mjf out/cove/gfx/event_pictures/buoy.dds 720 240
    python -B eventfilm/import.py second.webm out/beacon/mis/event_videos/beacon.mjf out/beacon/gfx/event_pictures/beacon.dds 720 240

将 out 中两份目录及外描述符交给装配方，重新登记两包，启用顺序为 cove、beacon。用尚未看过这两个事件的存档副本读档。第一窗关闭后让游戏推进一天，第二窗打开。换片只需更新所属包的两件素材和登记。没有播放器时显示各自 DDS。当前示例不安排并发窗口。

第二家写 picture = GFX_beacon_return，interface/beacon.gfx 提供原图。mis/event_media/beacon.txt 指向本包的 mis/event_videos/beacon.mjf。不同包请使用不同的键和文件名。单包内部沿用原解析规则。

## 装配

对已启用且逐个核验的本地解包目录，按启用顺序构造 root 与文件摘要映射的配对列表。将其交给 eventfilm/sources.hpp 的 mis::eventfilm::index_sources。调用方提供 read_checked(root, path, digest, bytes)，复验读取的声明字节。该辅助函数使用原有 mis_event_media_scan，需链接 mis_event_media。扫描两个平铺目录，按包校验影片归属，拒绝跨包重复键、同路径覆盖、缺片和跨包引用。失败即停止本次装配，不能复用上次结果。

将通过的路径加入文件视图的 required，保留原来其他服务的必需项，确保字符串与数组在挂载读取期间有效。打开文件前校验实际挂载根，读取后按对应摘要校验。通过同一个媒体窗口订阅与既有 eventfilm 提交与撤回。示例不替代运行时的受众核验、文件审核、挂载或窗口实现。独立测试 sources_test.cpp 需要 C++20 和 mis_event_media，启用断言运行。
