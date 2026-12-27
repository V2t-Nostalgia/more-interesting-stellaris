# 两位舰队作者使用同一 Lua 发布者

单机示例。作者各交一个完整的解包 Mod，使用自己的目录与全局唯一的词，保留各自的 mis/main.lua。下例使用两个独立的声明文件。作者可以提交待审核的建议，只有交付者在包外批准的副本可用于装配。不要让 Mod 把自己的待审文件当授权。

    {"folder":"academy","publisher":"mis_lua.dll","entry":"mis/main.lua","scope":"fleet","action":"academy_train","trigger":"academy_can_train","effect":"academy_lesson"}
    {"folder":"starwake","publisher":"mis_lua.dll","entry":"mis/main.lua","scope":"fleet","action":"starwake_survey","trigger":"starwake_can_chart","effect":"starwake_chart"}

每包的 action、trigger、effect 要与 Lua 返回表和原生事件一致。词由小写字母开头，可接小写字母、数字或下划线，总长不超过 63。目录名按 register_mod.py 限制。两包可用同一相对入口，词名和目录名不可重复。装配工具报告冲突词和双方目录，拒绝生成这一批。请重命名并重新审核，不依赖加载顺序。单机读档事件触发训练和测绘，玩家操作仍只走原生预声明的同步按钮。外部数据仅供本地显示。

## 交付者

运行前须有接入此发布者流程的独立宿主、已核准的基础描述、DLL 和完整包。默认五项不提供这些能力。以下在仓库根执行，使用 Python 3.11。路径示意中 reviewed 下的两个目录是最终审核过的包，输出 mis 目录须尚不存在。

    python -B plugins/lua/examples/fleet-packs/delivery/publish.py tools/register_mod.py D:/trusted/base.json D:/trusted/mis_lua.dll D:/trial/mis --pack D:/trusted/academy.json D:/reviewed/academy --pack D:/trusted/starwake.json D:/reviewed/starwake

逐包复用 assemble.py 和 register_mod.py。输出的 script_packages 每行都有自己的 script_delivery 和 mod_resources。基础描述必须是交付者掌管的干净输入，插件、摘要、规则和包清单在会话中保持只读。只安装生成的两个 DLL 副本，不要额外装入原模板。副本逐字节相同，独立模块各保留一份入口和一对句柄。任何改动均需重新审核、登记和冷启动。

在 plugins/lua/examples/fleet-packs 目录中运行以下两条命令，用现有 stage.install 生成两个全新的隔离用户目录。目标不得已有用户数据。

    python -B -c "from pathlib import Path as P; from stage import install; install(P('D:/reviewed'), P('D:/trial/both'), ['academy','starwake'])"
    python -B -c "from pathlib import Path as P; from stage import install; install(P('D:/reviewed'), P('D:/trial/solo'), ['starwake'])"

每次冷启动只改隔离 userdir。读取同一未触发过样例、有至少两支机动舰队的单人档副本。双包应记录两课结业和一张星图。单包只出现一张星图。两个事件独立随机选舰，按本场存档中 academy_lessons、starwake_charts 所在的舰队核对，不要求选中同一舰队。若出现 starwake fallback，不能算插件生效。

## 宿主接点

调用 select_all 核验启用项和实际内容，按返回的 root.filename() 回查声明。按核准模板摘要检查实际模块副本。每个模块在 Sources.publishers 中对应自己的 Expected 批次，并在 script::prepare 中分配独立路由及两份声明。加载与同步分派都要用真实发布者核对路由，不能让脚本选目录或代领另一行的句柄。

把每份入口存入只读快照的独立键。files::prepare 的可选映射只在加载期按已核验模块把固定请求 mis/main.lua 映射到该模块的键。没有已批准且已启用的对应项就拒绝，拒绝直接请求内部键。映射模式禁用枚举，普通未映射快照仍可枚举。本例单独使用舰队视图，未与正文、影片的资源视图合装。文件槽不构成对原生 DLL 的安全沙箱。
