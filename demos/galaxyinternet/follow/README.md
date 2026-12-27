# 银河网 · 两位作者的关注列表

在已生成的主包上叠加。使用 Python 3.9+ 标准库，输出须是新路径。示例从本目录运行。

```
python -B ../base/pack.py original
python -B follow.py original/galaxyinternet.zip galaxyinternet.zip
python -B check.py original/galaxyinternet.zip galaxyinternet.zip
```

用输出主包替换原主包，另外三站保持原样。将各包中的 .mod 和同名目录放入单机测试用 mod 目录，启用主包、northpost、starletter、tideport。简中单机读档或本国星球决议「打开银河网」。推荐右栏点关注，切「正在关注」。关闭后重新打开再切回来，点「取消关注」。右侧始终允许管理两人。单人时不混入另一条帖子，双人按样例时间排列。素材、文案和计数来自输入包。

## 作者如何换内容

- 关系属于当前国家。两位作者 ID 是 lin 和 shen，标记为 gifive_lin 与 gifive_shen。显示名、译文、动态通道内容和贴图不参与条件。改昵称保留 ID，换人要同步调整 AUTHORS、作者头像、简介、原帖与回复绑定，勿把旧 ID 转给新人。旧标记不会自动迁移。此例固定两槽，增加第三人需要重新设计筛选与分页。
- 在输入中改 gir4_p0name、gir4_p1name、对应 body 和回复串，右侧姓名从原帖复制。简介在 follow.py 的 bio 元组，头像沿用 face0、face1。双帖正文和回复分别由 lin.departure、shen.watch 绑定。保持首帖图层的名字、位置和来源键。第二条纯文字，独看时上移。媒体版本从带图位的主包生成，勿用静态主包覆盖。
- 关注与取消都是预声明 option 的 trigger 和 hidden_effect。重开取本国标记。原关注页历史 ID 跳转到四个集合页 gir4.8500 至 8503，回复用 8504、8505。列表内后退回首页，回复后退回筛选列表。外部消息不触发关注，不把正文、排序或点赞写入模拟。发现网站继续用 gir4.7 和原站点脚本。
- 生成器只适配现有 R4 命名、缩进和控件次序。升级基础模板后重新运行检查，实机复核四态、关闭重开、回复和站点。不要在已处理的包上重复运行。
