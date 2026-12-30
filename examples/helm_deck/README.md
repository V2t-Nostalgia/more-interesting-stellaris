# 舰队面板上的驾驶与导演

这是旧版导演台接入练习。下文依赖 `plugins/camera` 的行星镜头与独立驾驶宿主。R30 的 `camera` 不提供 `mis_camera_push` 和 `mis_camera_stern`，随包驾驶也不安装这些面板。当前分镜用法见[事件镜头](../../plugins/cinematography/README.md)。

依赖 helm、helm_movie、相机插件及原导演 Mod。界面可见、默认缩放、1280×720 客户区。单选空闲己方工程船，解除暂停，点「驾驶工程船」或按 F8。驾驶时界面让位，W 起航，轻点 A 或 D 微调。中键拖动环视，滚轮推拉，Home 复位。F8 交还后等待原航段结束。点「导演台 · 离港」打开母星剪辑台。拍摄移动主体前在星系内原生锁定单船，安排出港航线，再按导演台原步骤选净屏拍摄和离港。开台本身不下航单。

## 安装

1. 保留 helm 的同步按钮、脚本条件、选船校验和窗口驱动。把 deck.txt 放进 common/button_effects，两份本地化按语言放入 localisation。把 deck.gui.inc 插入宿主 main.gui 的 maingui_flag，与 helm 按钮同级。用这组入口替代 helm_movie 的单独 Director 入口，保留 movie_home_open。坐标按上述窗口舰队面板上沿标定，其他缩放请重新布局。
2. 每名观察者只持有一个 helm_movie::Viewer 和一份 camera::Look。键盘沿用 viewer.toggle() 请求、原同步 Take、版本回执。原生按钮点击已触发同步 Take，不能再发一次。仅在本机合法上下文中，在原 mis_helm_take 处理器前调用下例，传入变更前的回执版本。不要用外来船号选船。

```cpp
// viewer 是共享观察者。ready 沿用驾驶的地图输入检查。
const bool pending = viewer.control.request.pending;
if (!helm_deck::receive(viewer, ready, revision)) return;
if (!pending) start_confirmation_timeout();
validated_take(scope); // 原校验成功才发布 Seat 并推进版本
```

3. 宿主继续调用 control.grant(revision, seat, current, idle)，超时或拒绝取消请求。ready 应含世界、焦点、文本输入、暂停与界面过渡检查，已发出的键盘请求按原回执处理。使用同一线程或串行投递。不要把本地相机状态作为模拟判据。保留原选择变化和新航单让权。暂停清空按键，继续后重新按键。
4. 驾驶镜头保持 viewer.update 与 Look，电影使用同一 viewer 的 can_cast、begin_film、film 和 finish_film。拍摄中拒绝驾驶。不要给入口另存一份视角。离开世界后丢弃观察者。
5. 用 x64 MSVC 在仓库根先建好 `out/examples/`，再执行 `cl /nologo /std:c++20 /EHsc /utf-8 /Icore\include examples\helm_deck\test.cpp /Foout\examples\helm_deck.obj /Feout\examples\helm_deck.exe && out\examples\helm_deck.exe`。此例不提供窗口加载器，单独安装脚本无法驾驶。

## 同一局从面板切到离港，再回到键盘

先运行 `python -B examples/helm_deck/check_deck.py "已合并的练习 Mod 目录"`，参数指向有 common 和 interface 的目录。这个只读检查针对原样安装的示例片段，按源码比较按钮、脚本和两份标签，检查原导演台依赖。自行改过排版或文案时要相应调整检查。它不验证运行时的选船或还镜。

1. 空格走时，单选己方空闲单船工程舰队。点舰队面板上沿的「驾驶工程船 F8」。在已接管状态按 W，轻点 D，中键拖动并松开，Home 回正。F8 交还，继续更新观察者直到恢复地图。等原航段走完。
2. 选中工程船，点舰名旁的「前往」锁船。银河图第一次可能只居中，此时再点一次。等底部显示星系名、行星轨道可见，确认镜头随船移动，再进导演台。用原版右键移到母星旁的空处。船停后，点「导演台 · 离港」。在暂停的地图上右键较远的空处，确认舰队有出港航线。点空处收起挡住的位置面板，保留船锁定。
3. 在剪辑台点「净屏拍摄」和「离港 · 选角」，将中排的「推进 9 秒」和「跟距 103」各点一次，确认读数为 6 秒、78，再按 Ctrl+F9 和 Enter 选「一镜到底」。若仍暂停，空格走时。镜头推进 6 秒，以 78 跟船 4 秒，自行还镜。Ctrl+F9 显示界面，点上方「返回剪辑台」和「收起导演台」。
4. 等航单走完，单选该船按 F8。确认收到的是键盘请求对应的回执，能够重新驾驶，随后 F8 还镜。

新增的 `panel_to_keyboard` 单测在同一个 Viewer 上顺序验证面板交还、拍片互斥和键盘重入。每次保存当次的原视角。拍片时禁止接管，拍完不要自动夺回驾驶，也不要在开台时替玩家锁船、点航或开始录制。拍摄过程中原版模拟继续走时。只支持这里说明的离港连续镜头。


## 可调离港的依赖

从同一版 demos/movie/mod 安装 pair.txt、lens.txt 和简中标签。保留原剪辑台、作用域与锁定。推进按 9、6、12 秒循环，跟距按 103、78、140 循环。两个值只选择已有事件页。用下方「返回调参」保留选择，重新进离港页会重置。预览和净屏拍摄使用相同的相机效果。排航线时可先拉远再右键远处，航程太短会提前停船。还镜只恢复镜头，不撤销航单。

check_deck.py 会逐字比对上述三个原版示例文件。组合测试可临时去掉部署副本里的 lens.txt，确认检查失败，再恢复验证。脚本不检查游戏内是否真的锁船或收到镜头效果。
