# 银河新闻的本地写稿接口

本例适用于 4.6.2 单机简中、可信站点、一次启动只载入一个世界。玩家在政府政策页改变首次接触协议，关闭政府页，选本国星球的“打开银河网”决议，进银河新闻并点圆箭头。旧正文会留到新回件到达。没有通报时不会请求模型。

## 接入

Python 3.11+，标准库。在仓库的 demos/galaxyinternet/news 中运行，OUT 必须是新目录。以下命令使用同库静图双帖站。

~~~powershell
python -B test_desk.py
python -B joint.py ../base/mod/galaxyinternet ../base/posts.py OUT
python -B enable.py OUT
python -B -X utf8 service.py --model fixture --style wire
~~~

enable.py 只对刚生成的联合站副本运行一次。它给本国决议增加一行日志，把后台取稿逻辑并入唯一的联合供稿程序。若用 base/pack.py，插入 enable.py 调用的位置在 joint.py 之后、site 改名之前。重新审核 OUT/site 资源和 OUT/responder.py 的摘要，沿用 [联合站安装条件](JOINT.md) 和 [正文宿主](../../../examples/posttext/README.md)。不要再启动独立版 source.py。沿用原启动器在另一进程执行下行，BOX 是当场私有空目录 GAME/mis/mailbox，GAME 同级的 userdir/logs/game.log 必须由本次启动创建。

~~~powershell
python -I -B -u -X utf8 OUT/responder.py BOX --until-eof
~~~

启动器保持标准输入打开，结束本局就关输入，等供稿退出。换档、重开、换玩家一律重建进程、用户目录与信箱。同进程读档不在支持范围。服务可独立重启，不保存上一局稿件。只在受信机器用，回环端口无身份验证。日志与回件仅在本地，勿上传或作为脚本、选择、存档输入。

## 换风格或模型

停止 service.py 后任选一条重启，游戏与站点均不用改。第一条是确定性短讯，另一个内置样式是 wire。第二条要求已有授权、已预热、仅本机推理的 Ollama 模型，将 LOCAL_NAME 替换为现有模型名。不要填云端模型。示例不下载模型。

~~~powershell
python -B -X utf8 service.py --model fixture --style brief
python -B -X utf8 service.py --model LOCAL_NAME --style 以中性简讯报道
~~~

service.py 的 render(data, model, style) 是替换点。模型仅收到 facts 和系统提示词，服务负责回填两个关联字段。可以直接运行以下作者调用（保存为同目录脚本）。例子只含构造数据。

~~~python
from service import render
request = {"session":"a"*32, "request":"b"*32, "facts":[
    {"id":9, "date":"2210.1.1", "source":"on_policy_changed",
     "kind":"first_contact_protocol", "value":"cautious"}]}
print(render(request, "fixture", "brief"))
~~~

## 线协议

仅 POST http://127.0.0.1:18748/v1/news，UTF-8 JSON。最小请求和 HTTP 200 回件如下。

~~~json
{"session":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","request":"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb","facts":[{"id":9,"date":"2210.1.1","source":"on_policy_changed","kind":"first_contact_protocol","value":"cautious"}]}
~~~

~~~json
{"session":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","request":"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb","lines":["2210年1月1日 本国改用谨慎首次接触协议。","银河新闻快报 第bbbbbb号"]}
~~~

session 是供稿进程新建的随机值，request 沿用该次 news.contact 请求号，各为 32 位小写十六进制。稿号只为演示配对。事实以 session 和从 1 开始的原日志行号 id 联合定位，date 是事件的游戏日期，每月 30 天。同日由行号排序。只认本国 on_policy_changed 最新一条谨慎或积极通报。其后第一次从本国星球决议打开网站时会追加可选上下文。

~~~json
{"id":10,"date":"2210.1.1","source":"gi_open_network","kind":"owned_planet_decision","value":"open"}
~~~

## 加来源

照第二条的做法，先在只对单机玩家自有对象可用的事件中写固定标记，再在 desk.py 按文件名、完整日志行、枚举值和有效日期筛选。只交与当前主题相关的字段，在 facts 中明确新事件是否取代旧事实、换主题时清掉哪些上下文。补充错文件、残行、过期与反例测试，再同步修改提示词。不要把整行、存档、对象地址或其他国家的信息交给模型。决议只证明打开网站，不能据此断言遇见外星文明。日志没有认证，其他模组修改政策或日志格式后需要重新审核。

提示词示例为“仅用给定事实，第一行写不补零的年月日和首次接触协议，第二行写本国的新选择。谨慎对应 cautious，积极对应 proactive。不得添加动机、人物、结果。只输出含 lines 数组的 JSON 对象。”完整版本见 service.py 的 PROMPT。

## 回件与退路

保持 gir4_newstext=news.contact。回包不超过 1024 字节，只接受两个非空纯文本行，每行至多 32 个字符，最多 96 个 UTF-8 字节，低于正文层每行 192 字节。允许基本汉字、ASCII 字母数字和少量标点，详见 checked。正文须含不补零的事件日期、“首次接触”和正确选择，拒绝相反选择、额外字段、换行与格式指令。这只校验关键字和结构，作者还须检查模型是否添加了无依据的内容。

供稿进程单独开一个后台线程，其他频道继续工作。连接限时 0.4 秒，读取限时 2.8 秒，轮询总期限 3.5 秒。无服务、错误回件或旧请求号回退到原版政策短讯。回件时重读事实，变化则丢弃旧稿。忙或超出总期限给刷新提示，迟到结果不会改写已发出的回信。停用整套供稿时沿用宿主底文或上次成功内容。撤回时还原未运行 enable.py 的站点和原联合程序，再审核清单。
