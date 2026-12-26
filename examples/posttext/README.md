# 给现有文本框提供一份本地内容

给 Mod 增加 mis/controls.txt。每行一个顶层原生 instantTextBoxType 控件名、等号、一个内容键。例如

```
gir4_p0body=lin.departure
gir4_r0post=lin.departure
```

这里用的是 sample/mis/controls.txt 中的两个控件名。示例应答程序只处理 lin.departure，故意等 2.6 秒再回信，方便观察原文被替换。使用自己的页面时，替换等号左侧的控件名。换内容键时也要修改 sample/responder.py 中的 generate。

两个控件按同一个键取本局首次请求的结果。相同键只发一次，互不相关的内容使用不同键。作者负责保证同一页面只有一个匹配的控件，不在其他页面复用这些控件名。名称限定 1 到 15 位 ASCII 字母、数字和下划线。键最长 48 位，可另用点和短横线。UTF-8 无 BOM，最多 32 行。保留原文本供未到、超时和无服务时显示。

## 作者构建

Windows x64、MSVC、CMake、Ninja。将 MIS_INCLUDE 指向安装后含 mis/mis.h 的目录。

```
cmake -S . -B out -G Ninja -DCMAKE_BUILD_TYPE=Release -DMIS_INCLUDE=C:/sdk/include
cmake --build out --parallel 1
python -B -X utf8 sample/responder.py D:/PrivateSession/game/mis/mailbox
```

最后一行需要本场游戏私有的空目录，位于程序旁 mis/mailbox。只启动一个本地应答进程，退出时 Ctrl+C。sample 的 generate 是样站逻辑，换成自己的键和内容即可。每次新会话使用新目录，避免共享给其他用户。请求号只作关联，不提供身份认证。

## 运行条件

宿主先固定 Mod 声明并提供 read_file、on_world。配套提供方在当前自建事件窗的已验证更新中枚举 control_name，核对可见控件后以同一索引调用 control_value。返回值为空时不改控件，非空时在当前线程立刻复制，不能跨页保存控件或字符指针。失去页面就撤回窗口借用。退出世界取消任务，清除缓存。宿主须保留 DLL 到异步线程退出。这两个入口是示例的内部配套约定，公开 SDK 未变。默认五槽本身不能驱动该示例。

请求和回包都是紧凑单行 UTF-8 JSON，字段顺序见 sample/responder.py。一个请求只接受一份相同请求号和键的回包，等待最多 5 秒，返回一或两行普通文字，每行最多 192 字节。不接受转义、格式指令或额外字段。外部程序不决定原生选择、剧情与数值。本例没有图片要求，也不持久化正文到存档。
