# 多作品动态文字

每个作品在自己的 `mis/requires.txt` 单独请求 `posttext`，保留自己的 `mis/controls.txt`。平台按作品根目录逐份读取，同名控件由所在自建事件窗的 GUI 定义区分。作者无需合并文件。不同作品读取相同频道时仍共享内容。见 [使用说明](README.md)。

merge_controls.hpp 是把多个来源打包成**一个作品**的离线工具，只适用于输出单份声明的打包流程。它的合并限制不适用于同时启用的独立作品，运行时不调用它。

在 x64 MSVC 开发者命令提示符中从仓库根运行[合并检查](merge_test.cpp)。重复控件和坏行的诊断属于预期输出，末尾检查 PASS 和退出码 0。

~~~bat
if not exist out\examples mkdir out\examples
cl /nologo /std:c++20 /EHsc /utf-8 /Icore\include examples\posttext\merge_test.cpp /Foout\examples\merge_test.obj /Feout\examples\merge_test.exe
out\examples\merge_test.exe
~~~
