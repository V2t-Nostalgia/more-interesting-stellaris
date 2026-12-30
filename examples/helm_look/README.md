# 舰尾驾驶中自由观察

只需 C++17 和 plugins/camera/look.h。每个本地观察者保存一个 camera::Look。窗口和渲染由同一线程更新，跨线程时先按顺序投递到相机线程。默认构图来自驾驶追拍。

```cpp
#include "../../plugins/camera/look.h"

struct DriverView {
    camera::Look look;
    void leave() { look.reset(); }
    void frame(float& yaw, float& pitch, float& distance, std::uint64_t ms) {
        // 仅在驾驶持镜时调用。每帧重新取平滑后的船尾角和原始俯角、距离。
        look.apply(yaw, pitch, distance, ms);
        // 此后再做平台的偏航符号转换并提交原来的焦点和姿态。
    }
};
```

把下列窗口示例放在正常输入检查之后。Win32 使用 NOMINMAX 及 windowsx.h。仅在驾驶确认、拥有相机、窗口有焦点且无文本输入时进入。返回 true 表示事件已消费。失焦、取消、F8 退出、换船或重新接管时清除 middle 并调用 leave()。电影和地图保留原来路径。

```cpp
bool middle = false;
int x = 0, y = 0;
bool onView(DriverView& view, UINT msg, WPARAM w, LPARAM l, std::uint64_t ms) {
    switch (msg) {
    case WM_MBUTTONDOWN:
        middle = true;
        x = GET_X_LPARAM(l); y = GET_Y_LPARAM(l);
        return true;
    case WM_MOUSEMOVE:
        if (!(w & MK_MBUTTON)) middle = false;
        if (!middle) return false;
        view.look.drag(float(GET_X_LPARAM(l) - x), float(GET_Y_LPARAM(l) - y));
        x = GET_X_LPARAM(l); y = GET_Y_LPARAM(l);
        return true;
    case WM_MBUTTONUP:
        middle = false;
        return true;
    case WM_MOUSEWHEEL:
        view.look.wheel(float(GET_WHEEL_DELTA_WPARAM(w)) / WHEEL_DELTA);
        return true;
    case WM_KEYDOWN:
    case WM_KEYUP:
        if (w != VK_HOME) return false;
        if (msg == WM_KEYDOWN && !(l & (1LL << 30))) view.look.home(ms);
        return true;
    default: return false;
    }
}
```

中键松开后保留相对偏航和俯角。每像素 0.006 弧度，向下增加俯角。默认舰尾俯角 0.30，范围 0.10 到 1.40。每格滚轮向前将距离乘以 exp(-0.2)，默认 87，范围 60 到 800。Home 使用同一单调毫秒时钟，750 毫秒内沿短弧平滑回正，新拖动或滚动可打断。观察不发送航行输入，也不创建相机快照。

这是离线测试。用 x64 MSVC 在仓库根先建好 `out/examples/`，再运行 `cl /nologo /std:c++20 /EHsc /utf-8 /Icore\include examples\helm_look\test.cpp /Foout\examples\helm_look.obj /Feout\examples\helm_look.exe && out\examples\helm_look.exe`。
