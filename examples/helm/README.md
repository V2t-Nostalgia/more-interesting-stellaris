# 舰队操舵与航道交接

玩家使用 R30 的 `01-MIS` 和 `02-Helm`，从官方播放集启用随包驾驶作品。它自带一行 `helm` 的 `mis/requires.txt`，无需覆盖 `main.gui` 或模拟 Ctrl+F9。下文的训练 Mod、按钮和独立宿主仅供开发练习，不能直接接到随包插件。

使用隔离测试环境。需要宿主提供窗口动作、舰队作用域、模拟侧动作回执和原生同步按钮。核心 ABI 不变。只安装 mod 目录无法提供这些能力。

## 随包驾驶插件与公开示例

随包的 `mis_helm.dll` 在系内发船、转向和修正引导航向时，替本机玩家向游戏提交一条固定的舰队移动指令。它只能让本人已接管的舰队飞到当前星系内的坐标。插件按实际执行的目标确认航单，转向时单号可以不变。提交失败不会改点移动按钮。脚本和其他插件没有通用发令接口。

单机和所有联机房间都走同一条路。联机时，校验码锚点用于核对各端加载的插件是否一致，驾驶插件也计入锚点。

**叠窗接管。** 走时单选己方空闲舰队，按一次 F8。随包插件在按键和提交时核对当前选择，通过原版同步按钮请求接管，无需点击屏幕或关闭叠窗。等标题确认船号后再用 W 发船、A/D 转向。输入框占用焦点时操舵挂起。松开 W，按 S 减速。六个游戏日内按 W 恢复，或等速度自然恢复后再按 S。接管和移动看本次舰船与命令的回执。镜头锁定时先解除锁定再接管。

以下源码练习与玩家包中的 F8 操作分开使用。本目录的公开示例由宿主把操舵动作映射到同步按钮，系内移动也依赖点击。mis_helm_button_move_0 至 mis_helm_button_move_71 和 mis_helm_record 仅供示例宿主使用。随包作品不含这些按钮，随包插件也不注册这个词。本目录的 mis_helm.dll.words 描述随包插件。[训练模块](module.h)只登记 12 个词。自备宿主应单独制作匹配词表，与随包 13 词相比，去掉 `mis_helm_slow_on`、`mis_helm_slow_off`，增加 `effect mis_helm_record fleet|`。不要修改随包词表。下文的按钮接线和回执处理供实现示例宿主时参考。

## 试飞

1. 在原版概览中单选己方控制的空闲舰队，多舰时接管后先按左右方向键选成员、F8 确认，Esc 取消。无需开局事件、训练标记或快捷组。界面可见、输入框未占焦、正常速度，确保无任务、等待、战斗或调查。
2. 先空格解除暂停。F8 请求接管，等原窗显示已接管的船号并进入舰尾视角再按键。确认中会暂存操舵，拒绝即丢弃。按住 W 起航，A 左、D 右，可在原航段内反打。每次转过所需角度就放开方向键。只按 W 会沿实际船艏续段，持续直行的续段请求至少间隔 36 模拟步，等待新单期间不会补发。
3. 松 W，按 S 降档。S 降低速度上限，最多六个游戏日。随包插件在减速后按 W 成功发船时，另行请求恢复，限速状态看同步回执。公开示例的移动按钮会主动清除减速修正。松开全部键就不再请求新段，船沿原单走完再停。F8 退出时还镜并恢复界面，不撤销在途原单，随后可以原版右键点航。

### 核对减速与恢复

在己方已接管的点航段上松 W、点 S。看到 game.log 的 mis_helm Slow 后立即点 W，再在新航段内点 S。六个游戏日内同一舰队应依次出现 mis_helm Slow、mis_helm Resume、mis_helm Slow，另一舰队的限速应保持原状。空闲时 S 不启动航段。mis_helm NoSlow 表示恢复按钮已执行，但当时没有限速。单凭本机点击或航单回执无法确认速度变化。

**仅限旧版按钮练习。** 自备的示例宿主须同时装入 buttons.gui.inc 和配套按钮脚本。S 后的 W 仍发原版点航，并单独触发 mis_helm_button_resume。两个按钮在执行时检查舰队资格和会话，仅读写当前舰队的 mis_helm_slow。按钮可用性不依赖上一次限速的同步进度，防重复和移除检查放在效果内。保持按键顺序，避免按钮被其他窗口遮挡。

F8 的界面动作由示例宿主在本游戏窗口内切换 Ctrl+F9。只在进入前 UI 可见的条件下使用。失焦、暂停、输入文字时挂起，回到同船后请重新按键。普通无关键交给游戏。中键拖动环视和俯仰，滚轮推拉，松键保留，Home 平滑回正。驾驶中手动 Ctrl+F9 后由玩家控制显隐，暂停和退出时恢复界面。不要在隐藏界面时盲点。需预先确认按钮位置、选船、可见性和无文本输入状态。

### 飞往邻星系

接管后由 W 推进、A/D 对准已知通行航道。进入引导后可随时按 A 或 D 转出。松键后不会自动吸回，开离入口再驶入才重新引导。沿航道继续前进，由原版执行跃迁。抵达后若仍持有该航段，可立即按方向键继续驾驶。如果想返航，先往星系内飞离回程口再调头。拒绝时可开走。暂停或输入文字会清空旧按键，恢复后重新按键。

passage.h 只消费同一舰船、同一星系的有序船体坐标。crossing.h 分离入口几何、单次提交与到达复核。作者需提供 lane.h 的原生枚举、受检提交和回执实现，联编宿主和驾驶模块，加载合并后的面板、同步按钮及作用域。示例策略 byResolution 仅供试验，没有固定秒数或固定世界距离。跨系由原生引擎接管，切镜只用本地观察者。未授权部署时不要启用。

本例只声明航道服务，接入方须实现枚举、通行、提交和回执。目的地名称由脚本输出，显示文字需要配套的本地呈现服务。本次实机用本局日志中的原版名称绘制提示，航行逻辑不读取日志。示例的操舵按钮关闭点击和悬停音效，地图输入沿用原版。

## 接管和键盘归属

键盘与统一操纵入口调用同一份 control.h。F8 初次按下或接管动作调用 control.toggle()。接管中置 quit，本地退出后先恢复界面，再发一次 Leave。只有对应座位的 release 回执才显示已交还。未确认时本地已放开键鼠，检查遮挡和脚本日志。Esc 已取消选船时，原版右键仍需先选船。空闲时置 ask，由呈现线程重新检查本帧安全、焦点、暂停和界面。选择动作尚在派发时等它结束，期间的短点留在本次请求，拒绝或挂起立即清空。通过后清 ask，调用下例并送出 Take。等待时立即显示确认中。暂停提示空格后再试，忙船提示等原单，不符合资格时提示选己方空闲舰队。提交记录 take_dispatched 只代表调用了按钮处理函数。核对同舰队的脚本执行、take_confirmed 和船号。未收到回执时不得显示成功或自动补点。

只在游戏输入且 control.waiting() 或 control.active() 时调用 control.action(bit, down, repeat)，返回真就消费该键。W、S、A、D 对应 forward、brake、left、right。失焦、暂停或文本输入调用 control.suspend(true)，恢复前重查世界、成员、选中舰队和航单。通过后 suspend(false)，等待新的按下沿。真实换舰队、新单或授权失效才取消并还镜。界面读取同一个 driving()、waiting()、已确认船号和最近一次拒因。仅显示用状态不能触发模拟。示例中的透明 4×4 按钮保留为内部原生同步入口，已移出旧测试栏。适配时检查 GUI 缩放和遮挡，勿把命中它们当成键盘接管。

## 最小接管示例

只有练习宿主才把 buttons.gui.inc 放入主界面的 maingui_flag。随包作品不使用这个片段。Leave 在默认缩放下的中心为 (160,216)。Leave 必须在未选船时仍可用。宿主映射 F8 到 Take 或 Leave，确认之前不发模拟指令。先在正常界面操作。按 F8 退出，等界面显示，再选另一支空闲舰队后按 F8。忙船保持原单。

准入看 mod/common/scripted_triggers/helm.txt。mis_helm_eligible 是所有按钮共用的条件，mis_helm_can_take 另要求空闲。可加本 Mod 的船型、地域或所有权限制。Take 对舰队开放请求，在 effect 中按上述条件分流。mis_helm_busy 与 mis_helm_ineligible 仅向当前待决请求报告拒绝，不改变模拟或授权版本。运动按钮在 allow 和 effect 内各核一次。Take 对每个成员在船作用域调用 mis_helm_take。由本机回执解析实际舰队、完整船引用和星系，复核成员关系、无队列和无任务，发布一次新授权。世界代次必须非零，ID 0 有效。无效成员拒绝。按键和本地视图不提供对象号。

```cpp
// F8 请求时记下已见版本，再触发当前选中的原生 Take 按钮。
control.request.begin(revision);
// 返回呈现线程，每次刷新检查模拟回执。current 需重新读世界与成员关系。
if (control.grant(revision, grant, current, idle)) {
    bound = grant;
    show_ship(bound.ship);
}
```

每个观察者只建一个 helm::Control 和一个已确认的 Seat。接管超时或取消调用 control.cancel()。两种 Take 都把本国唯一的 mis_helm_return 标记移到新舰队，并写入 mis_helm_seated。面板和键盘都在枚举成员前写入 mis_helm_session。关窗后即使已取消选择，Leave 也只查发令国唯一标记并复核资格。交还清除三项旗标，mis_helm_release 只释放对应的本地座位。每次开始新请求重新确认空闲，不能用上一艘回执。

## 公开示例如何通过按钮确认航单

- mis_helm_selection 在 Take 的 allow 中恒真，只供本窗采集候选舰队。按钮自带的舰队作用域与 from 决定模拟对象和操作者。每端枚举同一批成员，本机选择的成员只用于跟拍和读取船艏。另选己方舰队时清空本地驾驶。
- Control.action 按下边沿入队，系统自动重复不入队。最多八个，满时舍弃最早的一个。首次 W 优先起步，起步前单按 A/D 无效。松键停止持续请求，已收的短点仍可跨越按钮派发和回执。同向再按也算新动作。连续转向按 16、10、6 模拟步递进，松键重置节奏。角度由本机驾驶模块选择真实船艏最近的一格，发出每次 5° 的相对目标，实际船体有转向过程。
- 每次派发保存动作回执版本。系内转向可以沿用原单号。执行中的目标必须与本次请求的世界、舰队、舰船、星系和坐标一致，未变化的旧单不算新回执。抵达后可立即按 A 或 D。若跨系动作仍指向恒星，只允许已在抵达时核实的同一动作、原坐标和原单号与新目标并存。玩家另下右键命令时保留原版新单并退出驾驶。旧动作已退、点航仍在时只等原目标结束。仅在观察过同单号、同目标的自然收尾，回执版本未变且同船已空闲时，先调用 course.retired(idle, sameReceipt, sawTail, tick)。有结果就派发该按钮，跳过这一帧 sample。一次最多补一次。若只由按住产生且已经松手，取消补发。停止、失焦或换船清 pending 和收尾记号。用实际回执和订单归属判断结果，不按固定毫秒数判败，不循环重发。
- 原窗显示请区分 waiting、active、suspended、已交还。保持宿主的输入框和 IME 优先。普通按键和右键交给原版，驾驶隐藏界面时接住左击以免丢选。不要用固定船号、编组或镜头姿态决定模拟目标。

## 舰尾机位

需要相机提供方支持 Follow::stern。自由观察需 plugins/camera/look.h。统一入口和窗口使用同一组本地动作，传入同一个 camera::Look 实例。

```cpp
// 仅在游戏输入且持有驾驶视角时，按实际事件任选一次调用
control.drag(look, dx, dy);      // 中键按住，客户区增量
control.wheel(look, steps);      // 带符号的滚轮格数
control.home(look, now_ms);      // Home 首次按下
// 在 orient 中，先做 chase.ease，再应用相对观察，最后转换原生角
look.apply(yaw, pitch, distance, now_ms);
```

每帧从船体构图重新算，松开中键保留偏移，Home 用 750 毫秒回正。失焦、交还和接管时 reset。用同一观察者已有的 Follow，勿为驾驶另建镜头。每份 Course 配一个持续存在的 helm::Chase。以下是呈现线程的顺序，退出或取消的那一帧也要执行。

```cpp
const bool riding = chase.sync(follow, course.keys.engaged,
                               camera::Subject{world, ship}, 87.f, .30f);
view.ride = riding;
follow.update(view);
chase.observe(follow);
```

world 是非零世界代次，ship 为己方可见船的完整引用。View 由提供方校验授权、保存及恢复视角。若镜头忙或丢失，不抢占也不自动重试。其他用途需等上一镜完成 update 后再申请。若宿主要求驾驶必须有镜头，申请失败就取消本地驾驶。

在 View::orient 中，仅当 ride 为真时，先用 `yaw = chase.ease(yaw, monotonic_ms)` 再转换为原生角。首帧对齐，之后以 160 毫秒时间常数沿短弧跟随。角度只来自呈现船艏。示例焦点高度取当前可见船位高度加 10 个呈现单位，每帧从船位重新计算。水平位置保持与同一船模一致。原生对象锁定会在出图前把船强制居中。需要中下构图时，仅在本例的 View 选用原生位置模式，保留 Follow 的目标、单观察者、验证和还镜流程。begin_ship 保存原视角并取得位置模式的焦点标识；following 必须核对该标识、同星系和原船，外部接手时让权。其余镜头继续使用默认对象锁定。若只能使用默认提供方，船会居中。

以下是位置模式在 orient 内写入姿态之前的示例，position 是本次通过可见性校验的船模位置。

```cpp
pose.x = position.x;
pose.y = position.y + 10.f;
pose.z = position.z;
pose.zoom = distance;
pose.pitch = pitch;
pose.yaw = nativeSign * chase.ease(yaw, monotonic_ms);
```

数值只适合该工程船，按船体尺寸调整。禁止将视角、时间戳或画面回送模拟。用 C++17 编译运行 chase_test.cpp 可独立验证接管、拒抢和跨界阻尼，接真实 Follow 时用 C++20。

## 公开示例的按钮接线

- 通过 control.course 访问唯一 Course。只把映射后的操舵动作交给 control.action。每帧传入空闲、点航、归属、当前单号和模拟步。idle 必须没有当前单、等待和动作，own 必须来自同一份模拟回执。没有当前单时传入无效单号。上次发出后尚未确认新目标时不重发。按键不携带角度、坐标、速度值或航线。相反输入可以提前发出，直行续段最短 36 步。按住转向的重复间隔见 turn.h。exit 只返回交还意图。
- 将返回值对应到 buttons.gui.inc 的各个 effectButton。宿主必须检查当前选择、可见性和授权，不能把外部内容接入按钮。丢焦时清空按住和待发输入。脚本在实际执行时再次校验，不能用本地预判替代。
- 发令前将本机船艏交给 bearing.h 的 sector，取最近的 5° 扇区，左加一格，右减一格，按 72 取模。无效时不发令。示例宿主从 mis_helm_button_move_0 至 mis_helm_button_move_71 中点击对应的按钮。按钮参数固定，定位角加 180° 后按 360° 取模。每段长度 36，原版 move_to 驱动真实船体。须同时装入 mod/common/scripted_effects/helm.txt。
- mis_helm_record 紧接 queue_actions，只记录本机本次移动的动作与目标快照。投送换单前在本机按世界、舰队、完整船 ID、星系、动作身份和目标核对唯一航单。模拟只检查归属、控制、资格、会话旗标和订单类型。旗标无法区分投送途中才被同型原版点航替换的订单。
- 运动按钮复用星系环境标，取消降速。退出保留在途订单。跨系时 mis_helm_lane_button_first 将操作者国家的序号设为 1，mis_helm_lane_button_next 加一。每次同步遍历可见邻星并将序号对应的恒星交给本地预览。匹配本机目标后点击 mis_helm_lane_button_go，脚本按同一序号重新枚举、检查通行并发单。预览与发单之间若可见航道集合变化，序号可能指向另一颗恒星。

在仓库根用 x64 MSVC 开启断言运行[操舵测试](test.cpp)和模块测试。前者模拟 S 后按 W。未提交减速时仍须等满 36 步才能续段，已提交但没有速度回执时继续等待。收到 `Course::speedReceipt(true)` 后，W 可立即发船。航单回执不能清除限速，收到 `speedReceipt(false)` 才确认恢复。后者检查模块登记、世界生命周期和基本操舵。

~~~bat
if not exist out\examples mkdir out\examples
cl /nologo /std:c++20 /EHsc /utf-8 /UNDEBUG /Icore\include examples\helm\test.cpp /Foout\examples\helm_test.obj /Feout\examples\helm_test.exe
out\examples\helm_test.exe
cl /nologo /std:c++20 /EHsc /utf-8 /UNDEBUG /Icore\include examples\helm\module_test.cpp /Foout\examples\module_test.obj /Feout\examples\module_test.exe
out\examples\module_test.exe
~~~

## 公开示例在独立宿主上的最小驾驶模块

只开船时装入本例 mod 和 buttons.gui.inc，取相邻 helm_deck 的 deck_drive 定义、同名界面按钮及文字。deck_direct 与导演事件可省略。游戏走时，在原生舰队面板点击「选择驾驶成员 F8」，标题确认后按 W，轻点 D，F8 交还。未接相机提供方时以标题、船体位置和原版地图按键为准，无需等到舰尾视角。

用 C++20 编译模块，包含 MIS SDK 和 module.h。以下 Port 由受信任的宿主装配提供，链接时实现。构建 DLL 时定义 MIS_BUILD_PLUGIN。

~~~cpp
#include "module.h"
using Driver = helm::module::Driver;
struct Port {
    static void poll(Driver&, decltype(&Driver::decide));
    static void detach();
    static void observe(mis_ref);
    static void effect(mis_ref, helm::module::Effect);
};
extern "C" void mis_plugin(const mis_host* host) {
    helm::module::Module<Port>::start(host);
}
~~~

- poll 在游戏线程读取本窗操舵动作与已确认的座位。用同一个 Driver.control 接受键盘与面板请求，先用 grant 核对回执代次、所选成员、舰队和空闲状态。收到每帧的状态后调用传入的 decide。只将返回的非空 Button 投给对应的预声明原生按钮。示例脚本按条件和按钮编号决定目标，Port 不接受外部坐标。
- observe 只采集当前舰队作用域。effect 的 take 使用 ship，lane_open、lane_blocked 与 lane_cursor 使用 planet，其他回执使用 fleet。mis_helm_lane_begin 在扫描前按舰队确认本机受众。提供方按声明复核当前回调中的临时票据，不把票据当作船号，也不跨帧留存。缺少可选帧服务时模块不注册。
- detach 撤销本窗绑定和未处理输入，清空接管回执。每次重新进入世界都要重新验证。未接管或交还后原版继续处理地图按键。
- 编译并运行 module_test.cpp 可检查无帧时拒绝、世界边界、票据种类、忙船拒接与发令。实机还需核对按钮出现、订单和船体位移，以及交还后同键恢复地图控制。

## 暂停后继续驾驶

按空格暂停时，可用原生地图。再次空格走时，松开旧键，再按一次所需方向。不用再按 F8。F8 用于交还。期间若已换船或下了新命令，原版命令优先。

作者只需维护一份 Driver。窗口按下、自动重复和松开都交给 control.action，返回 false 时继续原版分派。尤其别先吞掉全部松键。暂停、文本输入或失焦时调用 interrupt(unsent, hasReceipt)，传入是否还有未发点击及是否已有订单回执，同时撤掉适配层尚未投送的点击。不要撤销游戏已经接受的命令。

恢复焦点、结束输入且走时后，先检查真实选择和订单归属，再调用 resume(bound, actual, idle, own)。失败时不要强行重绑。挂起时 driving() 仍保留席位，active() 为假。前一轮按住、短点和重试不会跨挂起补发。原版收到按下的键，恢复后的重复与松开也继续交原版。两个模块须使用同一版头文件重新构建。回归用例见 module_test.cpp。

公开示例临近段末时，按钮可能在原单结束后才被处理。检查订单归属后，传入船体与本单目标在星系平面的差值（游戏单位），以 coast || driver.deferTurn(own, dx, dy) 作为 decide 的暂缓条件。示例按本船速度与实测投送间隔选取 10 单位，只有自己持单且队首为转向短点时才延迟消费。空闲后由原有调度发一次。交还、打断、新单检查仍排在发令之前。此阈值不是其他船型的保证。
