<!-- SPDX-License-Identifier: MIT -->
# 离线制作 MIS Alpha 玩家包

适用于 Windows x64 的 Steam《群星》4.6.2。预发行版可从 [GitHub Releases](https://github.com/V2t-Nostalgia/more-interesting-stellaris/releases) 下载。本页说明如何自行构建和校验玩家包。打包只用 Python 标准库，不访问网络，不运行安装器或游戏。

## 准备输入

在仓库根使用完整的 Python 3.11 或更新版本运行打包脚本。先按仓库构建说明执行 `tools\build-windows.cmd`，让 MIS 的 DLL 和 `MIS-Setup.exe` 位于 `out/bin/`。以下两项第三方软件由打包者在本地提供，放在 `out/deps/`，保留原文件名和许可。

| 来源 | 复现用版本 | 本地位置 |
| --- | --- | --- |
| [Python Software Foundation 的 Windows embeddable package (64-bit)](https://www.python.org/downloads/release/python-3119/) | CPython 3.11.9，原包名 `python-3.11.9-embed-amd64.zip` | 解压至 `out/deps/python/`，文件直接放在这层目录 |
| [Microsoft Visual C++ Redistributable x64](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist) | 安装器产品版本 14.44.35211.0 | `out/deps/vc_redist.x64.exe` |

Python 目录中会读取 `python.exe`、`python311.dll`、`python311.zip`、`vcruntime140.dll`、`vcruntime140_1.dll` 和 `LICENSE.txt`。保留内层标准库 ZIP。银河网的 `python311._pth` 由分件提供，内容仅指向该 ZIP。随 Python 提供的两个 VC DLL 参考版本为 14.38.33126.1。独立的 VC 安装器原样放入玩家包的 `Prerequisites/`，微软的下载入口可能更新。精确复现时请使用保留的对应版本。

来源和版本供复现时核对。脚本对本次提供的文件计算摘要。替换依赖时请自行核对来源、兼容性和再分发条款。组包保留仓库的 `LICENSE`、`LICENSES/MIT.txt`、`LICENSES/MPL-2.0.txt`、`LICENSES/nlohmann-json.txt` 和嵌入式 Python 随附的许可。分发时请一并提供适用的源码获取说明。

## 组包与复核

```powershell
python -B tools/package_release.py
python -B tools/package_release.py --check
```

首条命令在 `out/` 下暂存输入，生成并核对包，再写入 `out/release/`。第二条仅按当前输入重新计算预期内容并核对现有结果。排查差异时，可先在 `sources.json` 中找到 ZIP 条目，再按其 `source` 查找分件路径或外部映射。

| 输出 | 用途 |
| --- | --- |
| `Player.zip` | 解压后从 `README.txt` 开始。安装时先选 01-MIS，再按需选 Helm、GalaxyInternet、Crossing 或 Transit。 |
| `sources.json` | 每个 ZIP 条目的装配来源、字节数和 SHA-256。 |
| `deployment.json` | 去掉分件名前缀后，按 `game/` 或 `documents/` 目标路径列出的文件摘要。 |
| `anchor.json` | 核心、平台与提供者的摘要及全部加载且无脚本时的参考锚。实际值取决于游戏中加载的内容。 |
| `SHA256SUMS` | ZIP 和上述三份 JSON 的摘要。 |
| `NOT-READY` | 本地构建的未发布标记。 |

## 维护分件

- `distribution/root/` 直接对应压缩包根目录。`distribution/parts/<分件名>/` 下的 `game/` 和 `documents/` 分别对应游戏目录和用户目录。脚本递归收取这两棵树，新增作品无需登记文件清单。只把要交付的文件放在其中。
- [distribution/files.json](../distribution/files.json) 的 `imports` 将装配路径映射到仓库相对路径，仅用于分件目录外的输入，包括编译结果、本地依赖、许可、现有示例和站点源文件。同一目标只放一份来源。脚本拒绝路径越界、链接和目标冲突。
- [tools/package.py](../tools/package.py) 按目录顺序把分件的 `README.txt` 追加到根说明。它合并提供者和服务声明，根据本次 DLL 与词表重建 `game/mis/plugins.json` 和 `game/mis/services/plugins.json`。修改分件后重新运行组包和复核命令。
