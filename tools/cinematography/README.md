# Movie Stellaris · 本机摄影候选

## 工程与调用

先装配 tools/movie_project.py，保持它与 cinematography 文件夹同级。服务直接使用该模块的 export_for_mcp，原工程镜头按原数值类型传入。导出失败由同一模块提供逐镜字段诊断。包含事件目标时由导出器生成存在性检查。项目文档只保存角色和镜头，试镜时再绑定本局对象。

在 tools 所在的 Python 导入环境中，以下 session 为已初始化的 MCP 客户端，refs 和 scopes 分别由作者传入本局和剧情角色映射。

```python
from movie_project import load_project, preview
project = load_project(path)
request = preview(project, refs)
take = await session.call_tool("sequence_preview", request)
frame = await session.call_tool("camera_read", {})
script = await session.call_tool("sequence_export", dict(
    bindings=scopes, shots=project["shots"]))
```

实时预览和普通脚本共用同一套镜头求解。只保存角色与 shots。运行时通过 scene_list 选择本局 ref，导出时改用剧情作用域。两者都支持独立的 anchor_x、anchor_y、anchor_z 和 target_x、target_y、target_z 世界轴偏移。可用分量单独传入，省略不用的字段，不传 null。yaw_space 省略时按世界轴计算，显式填 anchor 时每帧将锚的水平朝向加到 yaw 上，偏移仍沿世界轴。请明确写出 transition。

## 最短接入

1. 在有受信任相机提供方的 Windows x64 实例中安装同版的 camera.dll 与 camera.dll.words 到 mis/plugins。每次开局用 `python -c "import secrets;print(secrets.token_hex(16))"` 生成新的 MIS_LENS，仅给这次游戏进程和本机 MCP 服务设置同一值。不要放进作品、日志或公共配置。进入可查看的星系。
2. 在独立 Python 环境运行 `python -m pip install -r requirements.txt`。在支持 stdio 的 MCP 客户端添加命令为该环境的 python，参数为 server.py 的绝对路径，给这个服务传入上一步的环境变量。单个服务连接一个实例。客户端可先列工具，首次场景调用才连游戏。
3. 调用 scene_list 和 camera_read。选取返回的 ref，把下面 A、B 换成实际引用。调用 sequence_preview。再读 camera_read，核对 active、take、segment、eye 和 target。最后调用 sequence_control，传入返回的 take 和 action 为 stop。

```json
{
  "bindings": {"pivot":"A", "look":"B"},
  "shots": [
    {"anchor":"pivot","target":"look","distance":340,"pitch":0.3,"yaw":0.9,"seconds":2.6,"transition":"cut"},
    {"anchor":"look","target":"look","distance":225,"pitch":0.2,"yaw":-0.5,"seconds":4.8,"transition":"arc"}
  ]
}
```

空白启动，没有内置工程。上述数字仅为调用示例。任意非空镜头数组按输入顺序播放。距离为场景单位，角度为弧度，时间为现实秒。Y 向上，偏航零朝 +Z，正向转到 +X。从锚点按角度与距离放置眼点，再看向目标。cut 直接切入并保持动态构图，arc 从上一构图平滑移动到本镜终点，首镜可从手摆视角起步。回读距离指眼点到注视点，异锚时与输入距离可以不同。

## 调整、重演和交给玩家

- 调整时重交整段并传 replace 为自己的 take。全段预检后替换。失败查报错镜号和引用，重新采集已失效的角色。accepted 代表已启动，生效看后续实际姿态。镜号从零起。
- sequence_control 的 replay 使用同一连接最近一次作品和当前物体位置，返回新 take。自然结束、stop 与断开释放占用。离开世界丢弃快照。若原生接管或场景发生变化，不能强制写回。换局重新列举和绑定。
- sequence_export 离线可用。给同一 shots 传脚本绑定，例如 `{"pivot":"scope","look":"event_target:beacon"}`。把 effect 嵌入普通事件选项的 hidden_effect。提前将可见对象保存为所需事件目标。requires 列出这些名字。scope 指当前作用域，selected 明确采用本机相机焦点。先检查作用域、同星系与目标存在条件。请在接收者本机调用，勿将本地焦点写入模拟。接收者需要插件与已验证提供方，省去 Python、MCP 和创作端环境变量。服务不写 Mod 文件，不执行脚本。

## 能力与隔离

scene_list 列出当前星系提供方可解析的对象。先按 kind、position 和连续两次位置变化选角色，复制完整 ref，无需拼接编号。heading 为弧度或 null。只有能从对应船体取得朝向的 ship 或唯一成员 fleet 才能用相对偏航。没有朝向的对象仍可用世界轴。换系回来也须重新列举并绑定。

版本提供方遍历空间选择表，按星系归属和原生可见性筛选。除 ship、fleet 和 planet（含恒星），可按现场情况出现 megastructure、ambientobject、debris、naturalwormhole、orbitalline、astralrift。没有独立星港别名。银河坐标、纯特效及无有效位置的记录不属于星系机位。进入权限和空间有效性不代表已调查，舰船另按所属舰队检查可见性。不要用列表推断资源、情报或屏幕遮挡。每帧重新解析，失去主体或相对朝向会中止。未提供本地化名称、跨系插值、模拟或治理操作。

## 开发和复建

候选接口，尚无公共默认参数。需 C++20、Windows x64、nlohmann/json 和实现 spatial_provider.h 的受信同版提供方。单独构建命令在本目录执行，变量指向所用构建的导入库和头文件根目录。

```powershell
cmake -S . -B out -A x64 "-DPROVIDER_LIB=$env:PROVIDER_LIB" "-DJSON_INCLUDE=$env:JSON_INCLUDE" -DMIS_CAMERA_MCP=ON -DMIS_CAMERA_SPATIAL_BORROW=ON
cmake --build out --config Debug
ctest --test-dir out -C Debug --output-on-failure
```

整树装配使用 MIS_CINEMATOGRAPHY 与上述两开关，并注入 mis_camera_provider 目标。脚本借用要求 life、refs、script 三组。camera.dll.words 是插件侧声明，首行为作用域位掩码，后续每行是动作名和可选参数签名。受信任装配应验证交付来源、路径和声明与注册批的一致性。没有提供方时禁止启用。撤回时关闭实例并移除成对交付物，原有构建路径保持可选。

studio.h 仅在呈现线程处理本地非阻塞命名管道，整段传输，按行返回 JSON。环境值前半区分端点，后半核对连接请求。仅用于受信本机账户。spatial_words.h 的 Player 同时服务普通脚本和外部预览，分离各自队列。spatial_provider.cpp 通过 shared_view.h 的 Viewer 取得唯一摄影票。独立版拥有本地 Control，联合驾驶构建定义 MIS_JOINT_HELM 并实现 viewer()，返回借用驾驶模块稳定 Control 的同一个 Viewer。驾驶已接管或等待授权时拒绝摄影，摄影中拒绝驾驶切换。禁止在摄影端自行签发驾驶许可。

提供方 inspect 直接读镜头并返回世界、观察者及星系。enumerate 只向同步回调传递可见对象。实际求解再次调用 visible_position。begin 保存原始快照，write 写入并更新内部镜头，finish 在仍属同一世界且安全时尝试恢复，forget 无写入清理。观察者、版本和权限验证由已验证提供方负责。适配未确认时保持关闭。
