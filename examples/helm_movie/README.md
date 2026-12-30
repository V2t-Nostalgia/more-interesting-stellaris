# 同一观察者驾驶与拍摄

这是旧版导演台接入练习。下文依赖 `plugins/camera` 的行星镜头与独立驾驶宿主。R30 的 `camera` 不提供 `mis_camera_push` 和 `mis_camera_stern`，随包驾驶也不安装这些面板。当前分镜用法见[事件镜头](../../plugins/cinematography/README.md)。

此例组合 examples/helm、demos/movie 和 plugins/camera。需要提供方支持本地受众核验、原生按钮、驾驶回执、局部呈现更新和连续运镜。示例不提供游戏加载器。保留原例的版本、可见性、所有权、输入焦点和分辨率限制。

## 接入

在一个本地呈现线程上，每位观察者只创建一个 `helm_movie::Viewer<Snapshot>`。Snapshot 是提供方原视角值，默认构造表示空，清空时不得访问世界。键盘和统一操纵入口引用同一对象。

```cpp
// 来自玩家本地输入，重复按键过滤和焦点判断由调用者执行
viewer.toggle();                              // F8 请求或交还
viewer.action(helm::forward, down, repeat);   // W
viewer.action(helm::right, down, repeat);     // D

// 原驾驶例完成本地请求和原生同步按钮回执后，每个有效呈现帧
viewer.update(view, {world, bound.ship}, 87.f, .30f);
```

- `viewer.control` 就是驾驶例的 Control。toggle 返回 true 只代表请求受理。由原 Take 按钮选船并回执，继续按原例调用 request.begin、grant、course.sample 和 course.exit。以 grant 校验的完整 Seat 为准。不得由外部输入提供船号、航向或模拟结果。失焦时 cancel，继续一次更新归还镜头。
- 在驾驶 View 的 begin_ship 内调用 `viewer.begin_drive(capture)`，用 `viewer.drive(step)` 核验保存的焦点，orient 只在 riding() 时应用 `viewer.ease(yaw, ms)`。finish 和 discard 分别接 finish_drive 与 discard_drive。停止后要跑完更新再允许拍片。
- 导演台沿用相机插件注册的原效果和时钟。cast 先检查 can_cast()，读取当前锁定的己方可见单船。begin 接 begin_film，sample 与 compose 通过 film(step) 每帧重新验证并读写本地姿态。导演片内的舰尾仍归 film，不调用驾驶。finish 接 finish_film，discard 接 discard_film。忙时拒绝，结束后不自动重试。
- 上述 capture、step、restore 都是同步且不抛异常的 `bool(Snapshot&)` 回调。capture 失败自行回滚。step 失败沿原路径收尾。换局或授权丢失只 discard，销毁旧 Viewer。勿保留快照引用。

## Mod 示例

将 viewer.txt 放入合并 Mod 的 common/button_effects，按驾驶例的方式将 button.gui.inc 放进相同的主界面容器一次。合入两例的内容，保留一个描述文件。此按钮只从自己选中的舰队进入所属国的母星导演台。按原例单选空闲工程船、走时、F8、W、D、F8。用舰队面板锁定主体，点 Director，点空处收起舰队面板，选净屏拍摄和离港，按原例用 Ctrl+F9 和 Enter 开拍。还镜后恢复界面，返回并收起导演台，恢复走时，等原单完成再单选工程船、F8。使用前验证布局没有遮住其他按钮。

独立检查可在仓库根目录的 MSVC x64 命令行先建好 `out/examples/`，再运行 `cl /nologo /std:c++20 /EHsc /utf-8 /Icore\include examples\helm_movie\test.cpp /Foout\examples\helm_movie.obj /Feout\examples\helm_movie.exe && out\examples\helm_movie.exe`。该测试使用本地假视图，不启动游戏。
