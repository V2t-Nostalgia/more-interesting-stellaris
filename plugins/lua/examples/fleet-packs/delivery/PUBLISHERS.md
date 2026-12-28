# 两位舰队作者使用同一 Lua 发布者

单机示例。作者各交一个完整的解包 Mod，使用自己的目录与全局唯一的词，保留各自的 mis/main.lua。下例使用两个独立的声明文件。作者可以提交待审核的建议，只有交付者在包外批准的副本可用于装配。不要让 Mod 把自己的待审文件当授权。

    {"folder":"academy","publisher":"mis_lua.dll","entry":"mis/main.lua","scope":"fleet","action":"academy_train","trigger":"academy_can_train","effect":"academy_lesson"}
    {"folder":"starwake","publisher":"mis_lua.dll","entry":"mis/main.lua","scope":"fleet","action":"starwake_survey","trigger":"starwake_can_chart","effect":"starwake_chart"}


动作、条件及事件须与 Lua 返回表一致。按[装配说明](README.md)分别准备两份作品并从播放集选择。
