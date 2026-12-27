# 行星推进

一次动作让本地镜头对准当前行星，从两倍距离平滑推近，到时交还原视角。用于单机演出。只在有受信任相机提供方的宿主上启用，基础 SDK 单独使用没有镜头能力。

在普通 country_event 的选项内写

```pdx
hidden_effect = {
    home_planet = {
        mis_camera_push = { distance = 92 seconds = 6 }
    }
}
```

已有 planet 作用域时只写里面一行。再试 `distance = 180 seconds = 10`。距离是相机缩放单位，取整数 60–400，时长为现实秒数，取整数 1–30。脚本立即返回。下一次本地更新才取景并开始计时。每次更新按已过时间采样，抵达结束时间的第一个更新直接还镜。游戏暂停期间只要本地更新继续，推进就继续。

在同一颗行星执行 `mis_camera_stop = yes` 会取消尚未开始的镜头或在下一次更新还镜。其他行星的停止、空闲时停止和忙时新镜头都不起作用。单镜头，没有队列。退出世界会丢弃旧快照。插件不锁键鼠，不发出完成事件，不把时钟、读值或本地中止反馈到模拟。

## 试用

把 mod 目录装为本地 Mod，外部描述文件沿用 descriptor.mod 内容并补上对应 path。启用 Mod 和配套插件，在单人局读取有母星的存档。左侧事件选项分别提供近景、远景、还镜和关闭。选择一次近景，等视角恢复后再点远景，中途按还镜。关闭也请求还镜。预设、事件重开和选项都在 [事件脚本](mod/events/mislens.txt) 里。卸载时同时禁用示例 Mod，避免未知效果。

## 接入

使用 ABI 1，提供 effect、scope、arg、log、on_world、each_frame。缺少任一项不注册。仅在完整世界与帧源可用时将两个词纳入可信交付声明。应在生成 delivery 清单前加入

```cmake
expect_words(camera.dll [=[
    {"mis_camera_push",false,2,"distance:int seconds:int",false,true},
    {"mis_camera_stop",false,2,"",false,true}
]=])
```

宿主提供实现 [port.h](port.h) 的链接目标 mis_camera_provider，再调用 add_subdirectory(plugins/camera)。目标缺失时不构建插件。提供方负责单机授权、世界与观察者核验、可见性、对象代次、相机互斥、快照及原生恢复。此版本要求 scope 返回可由提供方核验的世界内行星标识，不支持仅在同步回调内有效的借用票据。禁止缓存 mis_call、参数指针或裸对象。只在游戏线程操作。

begin 失败应无残留，pose 失败会请求 finish，finish 即使无法还原也要释放，discard 仅作世界失效清理。提供方应记录失败，不能在失去授权或世界变更后回写。镜头与驾驶共享时需要提供方仲裁。未实现移动跟拍。

在 x64 MSVC 开发环境，从工程根运行 `cl /std:c++20 /EHsc /Icore/include plugins/camera/check.cpp && check.exe` 检查注册、参数、取消、时间和世界切换。该测试用本地替身，不能证明游戏还镜。
