# 连续读帖样例

在带关注功能的原生主包上生成，使用 Python 标准库。先按原步骤构建 follow，再加入本样例，之后才换肤、接稿和生成可信资源清单。

```
python -B follow.py base-media.zip followed.zip
python -B check.py base-media.zip followed.zip
python -B stream.py followed.zip stream.zip
python -B check_stream.py stream.zip
python -B bindings.py stream.zip
```

bindings.py 针对带影片的模板。静态包省略最后一步。使用站点组合器时把 stream.zip 交给下一步，保留原有启用顺序和审核。只装 Mod 时可点中栏下方「向上」「向下」。滚轮要有支持当前原生窗的宿主输入适配。测试工具不参与玩家运行。

## 阅读顺序

推荐区依次显示林和沈、沈和橙子仓库、橙子仓库和咕噜。本地区同理。滚动一步只替换一条，用重叠的帖子维持阅读位置。没有总页数。只有一屏内容的关注列表继续按作者筛选。回复返回走原入口，在推荐或本地切到正在关注时保存来源锚点，点原标签或后退可回去。首页回到开头。样例按帖子吸附，无像素级惯性或无限加载。具体交互与版式供试玩评议。

## 改一篇帖子

例如换掉橙子仓库的消息。在输入包的简中本地化中改 gir4_p2body 和 gir4_r2post，作者和身份用 gir4_p2name、gir4_p2by，评论是独立的 gir4_r2reply0、gir4_r2reply1。头像和配图在原生 GUI 中由同一帖的图标引用。重建后检查两处列表位置和回复原文。新增账号请重新分配独立的帖子键、回复键、头像及事件，不能把同一个作者的不同帖子当作同一个通道。本生成器针对现有双行模板，不是任意 GUI 解析器。

动态配置保留 mis/controls.txt。用同一频道连接一篇稿和它的引用，例子取现有配置。

```
gir4_p1body=shen.watch
gir4_r1post=shen.watch
```

原行从下往上移动时控件仍叫 gir4_p1body。更正稿由受信供稿端使用原请求身份发布，固定正文框就地更新，滚动和回复不调用刷新。新内容不能改变作者、模板、模拟状态或选择。预写回复不会自动重写。可选的本地通讯社变体把本地首帖及回复映射到 news.contact，保持同一位置。

仅林的列表图位保留 mis_film。另一个原本同样使用日出素材的本地帖显式用 GFX_gir4_earth。无影片的锚点省略影片图标，避免离屏播放。真实撤销和回到影片后的重新播放由已有影片宿主管理。
