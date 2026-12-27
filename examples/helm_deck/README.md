# 舰队面板上的驾驶与导演

依赖 helm、helm_movie、相机插件及原导演 Mod。单机、界面可见、默认缩放、1280×720 客户区。单选空闲己方工程船，解除暂停，点「驾驶工程船」或按 F8。驾驶时界面让位，W 起航，轻点 A 或 D 微调。中键拖动环视，滚轮推拉，Home 复位。F8 交还后等待原航段结束。点「导演台 · 离港」打开母星剪辑台。拍摄移动主体前在星系内原生锁定单船，安排出港航线，再按导演台原步骤选净屏拍摄和离港。开台本身不下航单。

## 安装

1. 保留 helm 的同步按钮、脚本条件、选船校验和窗口驱动。把 deck.txt 放进 common/button_effects，两份本地化按语言放入 localisation。把 deck.gui.inc 插入宿主 main.gui 的 maingui_flag，与 helm 按钮同级。用这组入口替代 helm_movie 的单独 Director 入口，保留 movie_home_open。坐标按上述窗口舰队面板上沿标定，其他缩放请重新布局。
2. 每名观察者只持有一个 helm_movie::Viewer 和一份 camera::Look。键盘沿用 viewer.toggle() 请求、原同步 Take、版本回执。原生按钮点击已触发同步 Take，不能再发一次。仅在本机单机、合法上下文中，在原 helm43_take 处理器前调用下例，传入变更前的回执版本。不要用外来船号选船。

```cpp
// viewer 是共享观察者。ready 沿用驾驶的地图输入检查。
const bool pending = viewer.control.request.pending;
if (!helm_deck::receive(viewer, ready, revision)) return;
if (!pending) start_confirmation_timeout();
validated_take(scope); // 原校验成功才发布 Seat 并推进版本
```

3. 宿主继续调用 control.grant(revision, seat, current, idle)，超时或拒绝取消请求。ready 应含世界、单机、焦点、文本输入、暂停与界面过渡检查，已发出的键盘请求按原回执处理。使用同一线程或串行投递。不要把本地相机状态作为模拟判据。保留原选择变化和新航单让权。暂停清空按键，继续后重新按键。
4. 驾驶镜头保持 viewer.update 与 Look，电影使用同一 viewer 的 can_cast、begin_film、film 和 finish_film。拍摄中拒绝驾驶。不要给入口另存一份视角。离开世界后丢弃观察者。
5. 在本目录开发者命令行执行 `cl /std:c++20 /EHsc test.cpp && test.exe`。此例不提供窗口加载器，单独安装脚本无法驾驶。

## 同一局从面板切到离港，再回到键盘

先运行 `python -B check_deck.py <Mod目录>`，参数指向有 common 和 interface 的目录。这个只读检查针对原样安装的示例片段，按源码比较按钮、脚本和两份标签，检查原导演台依赖。自行改过排版或文案时要相应调整检查。它不验证运行时的选船或还镜。

1. 空格走时，单选己方空闲单船工程舰队。点舰队面板上沿的「驾驶工程船 F8」。在已接管状态按 W，轻点 D，中键拖动并松开，Home 回正。F8 交还，继续更新观察者直到恢复地图。等原航段走完。
2. 点击舰队名称旁的「前往」锁船。用原版右键移到母星旁的空处。船停后，点「导演台 · 离港」。在暂停的地图上右键较远的空处，确认舰队有出港航线。点空处收起挡住的位置面板，保留船锁定。
3. 在剪辑台点「净屏拍摄」和「离港 · 选角」，按 Ctrl+F9，再按 Enter 选「一镜到底」。若仍暂停，空格走时。镜头绕行 9 秒，跟船 4 秒，自行还镜。Ctrl+F9 显示界面，点「中止并返回」和「收起导演台」。
4. 等航单走完，单选该船按 F8。确认收到的是键盘请求对应的回执，能够重新驾驶，随后 F8 还镜。

新增的 `panel_to_keyboard` 单测在同一个 Viewer 上顺序验证面板交还、拍片互斥和键盘重入。每次保存当次的原视角。拍片时禁止接管，拍完不要自动夺回驾驶，也不要在开台时替玩家锁船、点航或开始录制。拍摄过程中原版模拟继续走时。只支持这里说明的离港连续镜头。
