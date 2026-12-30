# 从原生导演台调用连续镜头

以下为旧版行星镜头示例，只适用于另配的 `plugins/camera` 插件、词表与测试宿主。R30 的 `camera` 不提供下文的推进、舰尾动作。随包用法见[分镜说明](../../plugins/cinematography/README.md)。

依赖游戏内导演 Mod、camera 插件和可信的本地相机提供方。在玩家的单船舰队作用域调用 owner = { home_planet = { movie_home_open = yes } }。锁定己方可见单船，使用原生右键安排出港方向。导演台选净屏拍摄、离港选角、6 秒和跟距 78。确认后由普通事件在同一母星作用域依次执行以下声明。

```pdx
home_planet = {
    mis_camera_push = { distance = 158 seconds = 6 }
    mis_camera_stern = { distance = 78 seconds = 4 transition = arc }
}
```

两句必须在下一呈现帧前执行。前六秒从行星一侧过渡到船尾，随后陪飞四秒。持续时间使用本地时钟，模拟暂停时船会停在原地。需要提前结束时在同一行星调用 `mis_camera_stop = yes`。航线由玩家在游戏中设置，镜头只读当前锁定。不要把外部坐标、脚本消息或镜头状态转成航单。

## 装配

1. 从受信工程预先定义 CMake 目标 `mis_camera_provider`，实现 plugins/camera/port.h。在独立练习工程中使用旧插件目标和 planet 分派。启用 life。世界与逐帧订阅由独立平台实现提供，核心从安装索引选取组件。与已有世界所有者合装时保留一个完整订阅，不重复安装。此路径采用基础 planet 作用域，不能把借用模式的临时令牌当游戏对象号。
2. 按[登记步骤](../../docs/L3.md#registration)配套安装旧版 camera.dll 和词表，运行时按三条 planet 词及参数表整批校验。提供方与同一观察者的驾驶共享 Viewer。按下例在提供方生命周期内持有适配器，转发 port 的 cast、begin、sample、compose、finish、discard。普通推进和切镜仍须接自己的 pose 和 track。

```cpp
helm_movie::Director<Snapshot, Native> director{viewer, native};
```

3. Native 提供 cast()、acquire(mis_ref, Snapshot&)、readScene(camera::Scene&, Snapshot&)、writeScene(const camera::Pose&, Snapshot&) 和 restore(Snapshot&)，均返回 bool，不可抛异常。cast 固定主体，acquire 仅保存一次原视角，失败须自行回滚。每帧验证当前世界、观察者、可见性、同一舰队和成员。位置与船艏朝向取同一呈现帧。失去世界时 discard 不再访问旧对象。正常结束通过 finish 还镜。
4. 每次入局提供递增代号。仅在原生更新完成后、同一线程发送递增序号的 frame。离局先停止更新并确认 loss 成功，再清理旧依赖。宿主、插件和提供方的装配须匹配，只有脚本无法提供镜头。
