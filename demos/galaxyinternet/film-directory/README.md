# 给媒体版银河网接第二页

这个小例子从已经带有 mis_film 图位、双帖和前三站入口的四包副本开始。先备好图位导入工具、可生成目录的静图样站源码和支持媒体来源核对的宿主。示例不附影片。请在空目录使用自己的六秒有声短片，保留原件。

在源码根目录准备 mod/galaxyinternet 与同级 galaxyinternet.mod。只在副本执行一次升级。下列命令会在原图位保留全画面和宽高比，边缘可能留黑。

~~~bat
python -B eventfilm/import.py clip.mp4 asset/post.mjf asset/post.dds --window 540 177
python -B demos/galaxyinternet/film-directory/compose.py mod demos/galaxyinternet asset base-media.zip
python -B demos/galaxyinternet/directory/assemble.py base-media.zip generated demos/galaxyinternet/directory/example/orchard
~~~

compose.py 专用于这一版 28 个目录事件和 180 帧示例。它在 gi/third 后接 gi/more，复制默认隐藏的 more.txt，追加翻页按钮。保留主帖的 iconType 和既有 mis/event_media/post.txt。

~~~text
GFX_gir4_postfilm = "mis/event_videos/post.mjf"
~~~

只有 GFX_gir4_postfilm 改用 gfx/gir4/post.dds。回复仍指向 GFX_gir4_earth 和 earth.dds。以后换片只重新导出这两份 post 文件并更新资源登记。

第四站用目录示例里的 orchard.1、独立文章和返回脚本。解开 generated 下两包，按 galaxyinternet、northpost、starletter、tideport、orchard、giindex 排序启用，按实际文件重新登记全部六包。新增站点时把原有附加站和新站目录一起交给 assemble.py，输出到新目录，使用一份新 giindex。无需重改主站或给静态站添加媒体、正文服务。
