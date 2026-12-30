# OpenLeonidaMenu 简体中文版（最新 leonida-menu + 完整汉化 + 网页地图）

面向越狱 PS5 的 GTA VI（PPSA01547 / PPSA38500）故事模式开源内置修改器 **OpenLeonidaMenu** 简体中文版。

本版本合并了两条汉化路线：

- **上游最新功能**：基于 [jamesst20/OpenLeonidaMenu](https://github.com/jamesst20/OpenLeonidaMenu) 的 `leonida-menu` 分支最新代码（`eaeed01`），包含 Player Model 菜单、Dusk Compact 主题、最新载具/武器/角色功能及修复（比 v0.7.0 多 300+ 提交）。
- **零侵入显示层汉化**：采用显示层查表方案（`base/core/src/i18n.cpp`），不改内部 `row.id`、`settings.ini` 键名和 HTTP API；词表合并了 AGame43 人工精修的 4127 条词条，并补充了最新分支新增的 700+ 条词条（总计 4850+ 条），覆盖菜单、提示、错误消息、快捷轮盘、屏幕叠加信息（FPS/温度/警方状态）等。
- **配套网页地图中文界面**：附带 `web/page.html`（来自 [AGame43/OpenLeonidaMenu-zh](https://github.com/AGame43/OpenLeonidaMenu-zh)），完整汉化 ReSo72/leonida-map v1.2.0 前端界面、86 页网页修改器、566 个收集品与 1550 个地名，支持中英文双语搜索。

## 构建

- 使用 `ps5-payload-sdk` **master 分支源码**编译（含 14.23 CRT 修复），支持最新固件；在 PS5 14.23 上实测加载、运行正常。
- 云构建工作流：`.github/workflows/zh-build.yml`（ubuntu-24.04 + clang 18.1.8 + SDK 源码构建）。

## 安装使用

### 1. 内置修改器（ELF）

任选一种方式加载：

- **Payload Manager（端口 8084）/ DBsTools（端口 7788）**：将 ELF 上传为 `local/openleonidamenu/openleonidamenu.elf`，点击启动或调用 `loadpayload:local/openleonidamenu` 热切换。
- **Payload 端口推送（9021）**：直接推送到 `<PS5_IP>:9021`。

进入故事模式后左上角会显示中文加载提示；按 **`R3 + 方向键右`** 打开/关闭菜单。

### 2. 网页地图（可选）

1. 先安装并运行上游 [ReSo72/leonida-map](https://github.com/ReSo72/leonida-map) v1.2.0（浏览器访问 `http://<PS5_IP>:8113/`）。
2. 在游戏内置菜单中进入「设置 → 允许外部应用」并开启。
3. 将 `web/page.html` 上传到 PS5 的 `/data/leonida-web/page.html`，刷新浏览器即可生效。

## 汉化说明

- 显示层查表：未命中词条的文本自动回退英文，不会出现方框或乱码；游戏内原生中文字体渲染。
- 保留英文的内容：`foundBy` 搜索关键词；载具、人物、服装部件、涂装、服饰等游戏内数据名称（避免破坏匹配与功能逻辑）；少数品牌名与型号代号。
- 打包与测试：`make release`（需要 clang 18+ 与已安装的 ps5-payload-sdk master）。

## 致谢与协议

- 上游修改器：[jamesst20/OpenLeonidaMenu](https://github.com/jamesst20/OpenLeonidaMenu)（MIT）
- 初版汉化词表与网页地图汉化：[AGame43/OpenLeonidaMenu-zh](https://github.com/AGame43/OpenLeonidaMenu-zh)（MIT）
- 网页地图：[ReSo72/leonida-map](https://github.com/ReSo72/leonida-map)（MIT）

仅供个人主机单人故事模式使用。修改金钱、属性等数据会写入游戏存档，使用前请先备份存档。
