# 交付者操作

先用 [双包说明](../README.md) 中的 stage.py 落地待审目录。交付者独立审核 DLL、完整 Mod 和这里的一行声明。声明与生成的描述均放在 Mod 外，只有交付者可写。登记工具只记录内容，不判断玩法是否值得信任。勿从 Lua 自动提取授权。程序集与描述在整个会话中保持只读。

沿用基线 tools/register_mod.py 和可信的宿主基础描述。以下在仓库根执行，替换基础描述路径，输出文件必须不存在。

    python -B plugins/lua/examples/fleet-packs/delivery/assemble.py tools/register_mod.py D:/trusted/base.json plugins/lua/examples/fleet-packs/delivery/convoy.json D:/demo/c/userdir/mod/convoy D:/trusted/c.json
    python -B plugins/lua/examples/fleet-packs/delivery/assemble.py tools/register_mod.py D:/trusted/base.json plugins/lua/examples/fleet-packs/delivery/academy.json D:/demo/a/userdir/mod/academy D:/trusted/a.json

每次仅将一份输出以宿主已有的可执行文件 SHA-256 命名，部署到其 mis/profiles 下，选择对应 userdir 后冷启动。两份描述是两个独立交付物。无需另设选包开关。基础描述、宿主和插件须由交付者预先提供并保护。哈希登记无法防止有权限改写授权描述的人重新授权。

## 对接约定

- 静态路径继续使用 delivery.cmake 的 expect_words。静态批次优先。把固定插件和随包变化的插件分配给不同 DLL。不要同时部署同词的两个实现。
- 随包路径由可信提供方在宿主校验完成后、首次组服务表前读取同一描述。先用 files::verify_mod 验证 mod_resources 下全部内容，唯一启用项和描述符必须精确指向验证返回的根。外部描述符是以 LF 结束的 descriptor.mod 原文加一行 path="<正斜线绝对路径>" 和 LF。不要另寻脚本目录。
- script_delivery.folder 必须与资源根相符。publisher 是已审核的插件文件名。此示例仅支持 scope 为 fleet、一个空参数同步动作 action 和两个脚本标识符 trigger、effect。提供方将动作转换成 Expected，将脚本标识符分别补上空格等号空格 yes，生成同一路由下的 MIS_TRIGGER 和 MIS_EFFECT。脚本实际字节再次比对清单摘要后仅通过 files::prepare 发布 mis/main.lua。失配时不得授予相应能力。
- 提供方在 Sources 末尾交回 publisher 和 expected，指针及底层字符串须保活至宿主结束。核心依旧发现全部插件并经 admit 对批次准入。DLL 的 Lua 声明必须与核准内容一致，不能扩大授权。无提供方时不启用动态交付。
- 换 Mod 或改文件须重新审核、登记并重启。仅限单机隔离。默认五项未包含此提供方。通用补丁不携带运行库或适配代码。
