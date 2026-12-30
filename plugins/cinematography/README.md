# 给事件作者的分镜说明

使用 R30 的 `01-MIS`。在每个使用镜头的解包 Mod 根目录的 `mis/requires.txt` 中单独写一行 `camera`。按[运行声明](../../docs/MOD_RESOURCES.md)在播放集启用并重启，确认 `mis.log` 中有 `committed camera`。随包提供 `mis_camera_anchor`、`mis_camera_target`、`mis_camera_shot` 和 `mis_camera_stop` 四个动作，均可在 planet、country、fleet、ship 上调用。旧版导演台的推进和舰尾动作不在这份词表内。

用 `mis_camera_shot` 拍行星、舰船或舰队前，先让观看演出的玩家打开目标所在的恒星系，并确认他在自己的画面中能看见目标。房主能看到一艘船，并不代表来客也能看到。银河地图不能代替星系内部视图。镜头不会自动跳星系，也不会替玩家揭开战争迷雾。

请在观看者的国家事件中安排镜头。可以在事件内切换到行星、舰队或舰船取景，受众仍是事件的根国家。若找不到根国家，或该国家不是本机正在观察的国家，平台会记下 `camera: no local country event root` 并跳过请求。

例如，想从母星拍向恒星，可以在事件中先提示玩家进入母星星系，等玩家点击选项后再取景。在玩家国家事件的选项里写

```pdx
home_planet = {
    mis_camera_anchor = yes
    solar_system = { star = { mis_camera_target = yes } }
    mis_camera_shot = {
        anchor = saved target = saved
        distance = 220 yaw = 1 pitch = 0.45 seconds = 3
    }
}
```

距离使用场景单位，yaw 和 pitch 使用弧度，seconds 使用现实秒。把相机动作放在不影响剧情结果的表现分支。另见[离线导出和可选试镜](../../tools/cinematography/README.md)。

## 镜头没有开始，或中途还镜

先查观看者那台机器的 `mis.log`。下面两条都与目标有关，可能出在起点、锚点或注视目标上。

| 日志片段 | 发生了什么 | 可以怎样改 |
| --- | --- | --- |
| `S34 invisible` | 目标对这位玩家不可见 | 换成该玩家能看到的目标，或等侦察取得视野后再拍。 |
| `S34 outside 12 vs 7` | 示例中目标在星系 12，玩家正看星系 7 | 提示玩家进入目标星系，再让他开始。跨星系行程拆成两段，抵达后重新取景。 |

移动舰船可能在拍摄中跃迁或离开视野。把镜头安排在出发前或抵达后，拍摄期间保持星系视图。取景失败时也要让事件能正常继续。银河地图、视角切换中或无效对象也可能使拍摄失败，未必出现表中的两行。

## 多部作品同时播放

同一个 Mod 根目录里的脚本共用一对 `saved`，其他 Mod 各存各的。按作品首次提交有效镜头的顺序轮流使用视角，正在播放的作品可继续追加。无效镜头会在 `error.log` 留下诊断，之前排好的镜头继续播放。用 `mis_camera_stop = yes` 取消本作品的镜头并清空本作品的保存点。已接管视角时在本地帧还镜。正常播完也会清空该作品的保存点，下一段请重新设置。
