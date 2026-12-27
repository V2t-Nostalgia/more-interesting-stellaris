# 交付者操作

先用 [双包说明](../README.md) 中的 stage.py 落地待审目录。交付者独立审核 DLL、完整 Mod 和这里的一行声明。声明与生成的描述均放在 Mod 外，只有交付者可写。登记工具只记录内容，不判断玩法是否值得信任。勿从 Lua 自动提取授权。程序集与描述在整个会话中保持只读。

沿用基线 tools/register_mod.py 和可信的宿主基础描述。以下在仓库根执行，替换基础描述路径，输出文件必须不存在。

    python -B plugins/lua/examples/fleet-packs/delivery/assemble.py tools/register_mod.py D:/trusted/base.json plugins/lua/examples/fleet-packs/delivery/convoy.json D:/demo/c/userdir/mod/convoy D:/trusted/c.json
    python -B plugins/lua/examples/fleet-packs/delivery/assemble.py tools/register_mod.py D:/trusted/base.json plugins/lua/examples/fleet-packs/delivery/academy.json D:/demo/a/userdir/mod/academy D:/trusted/a.json

每次仅将一份输出以宿主已有的可执行文件 SHA-256 命名，部署到其 mis/profiles 下，选择对应 userdir 后冷启动。两份描述是两个独立交付物。无需另设选包开关。基础描述、宿主和插件须由交付者预先提供并保护。哈希登记无法防止有权限改写授权描述的人重新授权。

## 对接约定

- 静态路径继续使用 delivery.cmake 的 expect_words。静态批次优先。把固定插件和随包变化的插件分配给不同 DLL。不要同时部署同词的两个实现。
- 随包路径由可信提供方在宿主校验完成后、首次组服务表前读取同一描述。先用 files::verify_mod 验证 mod_resources 下全部内容，每个启用项和外部描述符必须精确指向各自验证返回的根。外部描述符是以 LF 结束的 descriptor.mod 原文加一行 path="<正斜线绝对路径>" 和 LF。不要另寻脚本目录。
- script_delivery.folder 必须与资源根相符。publisher 是已审核的插件文件名。此示例仅支持 scope 为 fleet、一个空参数同步动作 action 和两个脚本标识符 trigger、effect。提供方将动作转换成 Expected，将脚本标识符分别补上空格等号空格 yes，生成同一路由下的 MIS_TRIGGER 和 MIS_EFFECT。脚本实际字节再次比对清单摘要后仅通过 files::prepare 发布 mis/main.lua。失配时不得授予相应能力。
- 提供方在 Sources 末尾交回 publisher 和 expected，指针及底层字符串须保活至宿主结束。核心依旧发现全部插件并经 admit 对批次准入。DLL 的 Lua 声明必须与核准内容一致，不能扩大授权。无提供方时不启用动态交付。
- 换 Mod 或改文件须重新审核、登记并重启。仅限单机隔离。默认五项未包含此提供方。通用补丁不携带运行库或适配代码。

## 同时启用普通包

从仓库根调用，假设两个包已按上一级说明分别装到 academy、hello。只生成一个可信描述。不要在同一文件上连续覆盖 mod_resources。

    python -B plugins/lua/examples/fleet-packs/delivery/assemble.py tools/register_mod.py D:/trusted/base.json plugins/lua/examples/fleet-packs/delivery/academy.json D:/trial/userdir/mod/academy D:/trusted/out.json --content D:/trial/userdir/mod/hello

每个目录独立执行 register_mod.py。mod_resources 仍是舰队包，content_resources 保存其他包的同型登记项。script_delivery 指定审核后的 folder、publisher、entry 以及动作和脚本。旧声明省略 entry 时仍为 mis/main.lua。换启用顺序或停用已登记包无需重做描述。改内容、授权或增加新包须重审。

宿主在提供方内包含 select.h。把 profile、绝对 userdir、宿主预先核准的发布者和文件校验函数交给 mis::fleet_delivery::select。不要把声明自报的发布者当作核准值。每个启用项均要匹配独立登记、完整文件清单和外部描述符。未启用的包不读。重复项、未知项、冒用入口或清单不符均不授予舰队能力。同路径同字节也不做覆盖。不要从其他包或 DLL 邻接位置补件。

    auto input = mis::fleet_delivery::select(profile, user, "mis_lua.dll",
                                             regular, pinned, read, sha);
    if (input) rows.push_back({mis::fleet_delivery::entry, input.bytes});

regular(path, directory) 拒绝链接，pinned(path, digest) 核验普通文件，read(path) 返回原始字节串，sha(bytes) 返回小写 SHA-256。仅在 input 有效时合入唯一入口并提供该发布者的声明。让 input 保活到统一装配调用一次 files::prepare 完成复制。无舰队包仍保留普通插件的准入。共享文件表不提供读取保密性，发布者授权还须在实际插件加载及同步调用时核验。
