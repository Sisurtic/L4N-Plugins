# L4N PluginCore 平台

## 插件介绍

已发布的插件（DLL 在各自的 Release 里下载）：

| 插件 | 说明 |
|---|---|
| [PluginCore](https://sisurtic.github.io/L4N-Plugins/plugincore) | 为插件提供统一的事件总线、绘制调度、跨插件通道、实体与面板数据访问、颜色平台与自绘菜单。 |
| [InfoList](https://sisurtic.github.io/L4N-Plugins/infolist) | 将指定数据常驻绘制，可自定义字号/位置/颜色阈值等。 |
| [ThreatAlert](https://sisurtic.github.io/L4N-Plugins/threatalert) | 在画面上标记进入设定距离的感染者。 |
| [GlowMark](https://sisurtic.github.io/L4N-Plugins/glowmark) | 为武器、道具与感染者加上高亮标记，隔墙也能看见。 |
| [SkillReport](https://sisurtic.github.io/L4N-Plugins/skillreport) | 把做到的技巧动作播报进击杀面板。 |
| [NavGuide](https://sisurtic.github.io/L4N-Plugins/navguide) | 在地图上画出通往终点的导航路线，并标出走不到的区域。 |
| [DemoManager](https://sisurtic.github.io/L4N-Plugins/demomanager) | 自动或手动录制 demo、管理已录制的 demo 文件，并可为 demo 播放设置 Tick、Lerp 与刷新率。 |

Left 4 Dead 2 的 L4N 宿主插件平台。PluginCore 为插件提供统一的事件总线、绘制调度、跨插件通道、实体与面板数据访问、颜色平台与自绘菜单；插件只需实现 `IL4NPlugin` 接口并在绑定时读取接口表，即可使用平台的全部服务。

本仓库只发布**接口包与编译好的平台 DLL**。PluginCore 本体与各功能插件均为闭源，不在此发布。

## 内容

- `include/` — 接口头文件（可自由用于开发自己的插件）
  - `l4n_plugincore_api.h` — 平台接口表：事件、Paint、通道、生命周期、实体、面板、性能采样、自绘菜单、颜色解析与指定登记
  - `l4n_plugin.h` — L4N 宿主的插件接口基类（**该接口的权利归宿主作者所有，不在本仓库的 MIT 许可范围内**，随附仅为编译插件所需）
  - `runtime.h` / `sdk.h` / `win32.h` — 共享基础头（其中 `sdk.h` 为 Source 引擎 ABI 布局的事实性声明）
- 平台 DLL — 见本仓库的 Releases（`L4N_PluginCore.dll`，i686 / Windows）

## 使用

1. 从 Releases 下载与接口版本匹配的 `L4N_PluginCore.dll`，放入 L4N 宿主的插件目录。
2. 自己的插件在代码中包含 `l4n_plugincore_api.h`，通过宿主的插件接口取得 PluginCore 接口表后按版本判读使用；接口表只追加不改动，按 `size` 与 `version` 判读可用字段。
3. 接口版本以 `include/l4n_plugincore_api.h` 中的定义为准。

## 许可

- `include/` 下除 `l4n_plugin.h` 外的头文件以 MIT 许可发布（见 `LICENSE`）
- `l4n_plugin.h` 是 L4N 宿主的插件 ABI，权利归宿主作者，不适用上述许可。
- 平台 DLL 为免费发布的闭源二进制，可随自己的插件一同分发。
