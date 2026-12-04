# L4N PluginCore 平台

Left 4 Dead 2 的 L4N 宿主插件平台。PluginCore 为插件提供统一的事件总线、绘制调度、跨插件通道、实体与面板数据访问、颜色平台与自绘菜单；插件只需实现 `IL4NPlugin` 接口并在绑定时读取接口表，即可使用平台的全部服务。

本仓库只发布**接口包与编译好的平台 DLL**。PluginCore 本体与各功能插件均为闭源，不在此发布。

## 内容

- `include/` — 接口头文件（可自由用于开发自己的插件）
  - `l4n_plugincore_api.h` — 平台接口表（当前 API 版本 v17）：事件、Paint、通道、生命周期、实体、面板、性能采样、自绘菜单、颜色解析与指定登记
  - `l4n_plugin.h` — L4N 宿主的插件接口基类（**该接口的权利归宿主作者所有，不在本仓库的 MIT 许可范围内**，随附仅为编译插件所需）
  - `runtime.h` / `sdk.h` / `win32.h` — 共享基础头（其中 `sdk.h` 为 Source 引擎 ABI 布局的事实性声明）
- 平台 DLL — 见本仓库的 Releases（`L4N_PluginCore.dll`，i686 / Windows）

## 使用

1. 从 Releases 下载与接口版本匹配的 `L4N_PluginCore.dll`，放入 L4N 宿主的插件目录。
2. 自己的插件在代码中包含 `l4n_plugincore_api.h`，通过宿主的插件接口取得 PluginCore 接口表后按版本判读使用；接口表只追加不改动，按 `size` 与 `version` 判读可用字段。
3. 当前版本：PluginCore 0.24.22 / API v17。

## 许可

`include/` 下除 `l4n_plugin.h` 外的头文件以 MIT 许可发布（见 `LICENSE`）；`l4n_plugin.h` 是 L4N 宿主的插件 ABI，权利归宿主作者，不适用上述许可。平台 DLL 为免费发布的闭源二进制，可随自己的插件一同分发。
