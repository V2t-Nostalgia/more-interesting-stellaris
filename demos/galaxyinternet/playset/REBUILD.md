# 从源码装配银河网联合示例

> 本文记录独立示例的制作流程。使用现有能力的普通 Mod 由官方播放集启用，无需重新登记。发行分件的维护流程见[打包说明](../../../docs/PACKAGE.md)。

在源码根执行。需要 Python 3.11、Pillow、NumPy 和一份可用于中文排版的本地字体。保留 Git 文件原始字节，选用新输出目录。重建无需游戏、运行库、模型或联网。播放器用的媒体先由素材作者准备好。

```
python -B demos/galaxyinternet/playset/rebuild.py out --assets artwork --font FONT
```

把 FONT 换成本机字体路径。artwork 不随代码提供。使用有权使用的作品，目录结构如下。

```
artwork/
  post.mjf
  post.dds
  portraits/
    gardener.png  lin.png  luo.png  qiao.png  shen.png  watch.png  zhou.png
  scenes/
    array.jpg  fruit.jpg  lift.jpg
```

示例按 320×180 片位试装。自行制作影片时可用下列导入命令，需 FFmpeg。首帧和影片要来自同次导入。换尺寸请一并检查控件布局。

```
python -B eventfilm/import.py INPUT.mp4 artwork/post.mjf artwork/post.dds --window 320 180 --fit contain
```

## 交给审核者的东西

构建从 base/pack.py、news/joint.py 生成首站和联合供稿，再加入影片、关注、连续阅读、皮肤、通讯社、居民发言与站点目录。原始图片只复制到临时目录。输出 out/assets.json 记录本次素材和字体摘要。out/plan 保存目录、独立站包、来源、控件和审核文件。out/userdir 是装配输入的一部分，里面的 mod 还没有展开全部第三方站点。勿将它直接当作安装目录。

与源码一起保留输出的相对位置。核对 plan/review.json 中九包顺序、每位站主程序、参数、控件与资源，另行留存审核通过的摘要 PIN。审核和装配分开，构建命令不自动授权任何程序。新闻服务 userdir/service.py 也要独立核准。对计划和完整安装副本分别执行

```
python -B demos/galaxyinternet/playset/verify.py out/plan PIN
python -B demos/galaxyinternet/playset/check_news_feed.py out/plan PIN INSTALLED_MOD
```

第二步前由既有受信安装端调用 install_review.assemble_review，传入已核准的宿主配置、独立保管的站主程序摘要和私有暂存写入函数。详见同目录 README.md。使用返回的资源配置和启用顺序，成功后才交给获准的环境。装配工具不会自行启动站主代码。玩家不需要导入器、回放程序或测试存档。

## 改一篇稿或换一个站

- 林、沈由 voices/voices.py 中的枚举决定发言，列表和引用各复用一个帖子键。更新文字后重建，走一遍滚动、关注、引用和返回。银河动态按本局事实倒排，无事件时保留日常帖。宣战只在本地处理。
- 本局首次接触协议变动先发快讯。新闻、本地首帖与其引用共用 news.contact。单世界使用一套全新信箱，先启动独立审核的本站新闻服务，再启动该站唯一供稿程序。若已订阅，成稿复用原请求号，保留首封回件。未收到政策通报时显示自动刊登提示。更换采编端见 ../news/AUTHOR.md。玩家阅读无需点击刷新。
- 夜航灯塔见 ../lantern/README.md。另两家独立作者作品放在 guests/aurora 和 guests/beacon。按 playset/build.py 的站点参数次序选取作者目录。更改本站组合只需改 rebuild.py 末尾列出的作品并重新审核，无需让宿主识别站名、事件或文案。
- 只验证单站或只想做静图时，直接使用 base/pack.py 和 playset/build.py --static，见本目录 README.md。该路径无需影片、美术依赖、联合装配器或新闻服务。宿主与插件无需导入 demos 目录。
