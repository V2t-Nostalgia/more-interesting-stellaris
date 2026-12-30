<!-- SPDX-License-Identifier: MIT -->
# 在 Windows x64 上构建 MIS

在仓库根目录运行下列命令。构建只用源码、随仓库提供的头文件和本机编译工具，无需安装或启动游戏。

```bat
tools\build-windows.cmd
```

## 准备环境

- 使用 Windows x64 和 Visual Studio 2022 或 Build Tools 2022，安装「使用 C++ 的桌面开发」工作负载。需要 x64 MSVC、MASM、Windows SDK 及其导入库。已验证 MSVC 14.44.35207 和 Windows SDK 10.0.22621.0。
- 安装器使用 Windows 的 .NET Framework 4.x 编译器 `%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe`，并引用 Windows Forms 和 System.Drawing。
- 确保 `python` 指向 64 位 Python 3，且同一环境可以导入 `pefile`。验证所用版本为 Python 3.13.5 和 pefile 2023.2.7。缺少依赖时可运行 `python -m pip install pefile==2023.2.7`。准备好环境后可以离线编译。
- 确认仓库中的 `third_party/json/include/nlohmann/json.hpp` 和配套头文件完整。使用 nlohmann/json 3.12.0，无需另行链接 JSON 库。

命令入口会复用 x64 Native Tools 命令提示符。普通命令提示符下，脚本调用 Visual Studio Installer 的 `vswhere.exe` 选择带有 x64 C++ 工具的最新安装。需要指定工具集时，先打开对应的 x64 Native Tools 命令提示符。

## 输出与核对

成功后在 `out/bin/` 中取得以下文件。

| 用途 | 文件 |
| --- | --- |
| 启动、核心与 Windows 运行支持 | `d3d9.dll`、`mis_core.dll`、`mis_native.dll` |
| 驾驶、镜头与媒体 | `mis_helm.dll`、`camera.dll`、`music.dll`、`eventfilm.dll` |
| 文本、国家信息与本地服务 | `posttext.dll`、`gi_country.dll`、`local.dll` |
| 安装器 | `MIS-Setup.exe` |

构建会在 `out/` 下创建临时目录，按相对路径放置源码和头文件。核心和 Windows 运行支持的编译日志分别保存在 `out/core.log` 和 `out/platform.log`。编译期间生成的导入库、对象文件和转发表随临时目录一同移除。编译失败时请检查退出码和日志，`out/bin/` 可能仍保留上次成功的文件。制作玩家包使用 [package_release.py](../tools/package_release.py)。

加载器的构建脚本用本机系统目录里的 `d3d9.dll` 生成转发表，在 Python 进程内核对导出名称、序号和转发目标。构建出的同名 DLL 来自 MIS 源码。系统 DLL 和 Windows SDK 库均无需复制或分发。不同系统的导出表、不同 MSVC 工具集可能产生不同字节。.NET Framework 编译器还会写入时间戳和模块标识。验证发行包时请使用同一次构建的全套文件和相应清单。

## 源码与许可

- [platform/windows](../platform/windows) 包含 Windows 加载器、运行支持、本地服务、驾驶及镜头衔接代码。版本数据只对应 Stellaris 4.6.2 Windows x64（Steam build 27144646）。本目录的运行实现采用 MPL-2.0，已有 MIT 标记的文件沿用 MIT。以文件中的 SPDX 声明为准。
- 构建直接复用仓库的核心、插件、事件影片、安装器和示例源文件。驾驶部分复用 `plugins/camera`、`plugins/viewer`、`examples/helm`、`examples/helm_deck`、`examples/helm_movie` 的共用头文件。运行版的 `crossing.h`、`members.h`、`module.h` 单独放在 `platform/windows/helm`，与作者示例的实现有差异。
- nlohmann/json 由 Niels Lohmann 及贡献者提供，采用 MIT 许可，第三方声明随库保留。Ero Carrera 的 pefile 采用 MIT 许可，仅作构建工具使用。Visual Studio、Windows SDK 和 .NET Framework 由本机提供。
