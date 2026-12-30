# OpenLeonidaMenu 简体中文版（含 Leonida Map 网页全汉化）

面向越狱 PS5 的 **GTA VI（Miami Simulator 6）** 故事模式开源内置修改器 **OpenLeonidaMenu v0.7.0** 完整简体中文汉化版，配套提供 **ReSo72/leonida-map v1.2.0** 网页实时地图与修改器的全量中文热覆盖页面（`page.html`）。

- **适用游戏**：`PPSA01547` / `PPSA38500`，版本 `01.002.001` 与 `01.003.001`
- **适用系统**：使用最新 `ps5-payload-sdk`（`master` CRT）编译，支持 **PS5 / PS5 Pro 4.03 ~ 14.42**（实测 PS5 Pro 14.40 稳定运行）
- **上游致谢**：
  - 内置修改器上游：[jamesst20/OpenLeonidaMenu](https://github.com/jamesst20/OpenLeonidaMenu)（基于 `v0.7.0-menu` / `e3912cf`，MIT 协议）
  - 网页实时地图上游：[ReSo72/leonida-map](https://github.com/ReSo72/leonida-map)（配套 `v1.2.0`，MIT 协议）
- **开源协议**：MIT，见 [LICENSE](LICENSE)（原版英文说明见 [README_EN.md](README_EN.md)）

> 仅供个人主机单人故事模式使用。修改金钱、属性等数据会写入游戏存档，使用前请先备份存档。

## 汉化特性

- **零方框原生中文渲染**：基于显示层无侵入翻译（`base/core/include/core/i18n.hpp`、`base/core/src/i18n.cpp`），自动触发游戏内原生中文字体渲染，不改动内部 `row.id`、配置键名（`settings.ini`）与 HTTP API，完全兼容原版配置与网页地图控制。
- **全菜单深度覆盖（4,127 条翻译词条）**：
  - 主菜单、角色、属性、通缉、载具、传送、武器、世界、物体编辑器、保镖、动画、粒子、杂项、设置、快捷轮盘及底部按键提示全汉化。
  - **生成载具**：绝大多数车辆自动读取游戏官方中文名，并补齐 20 种英文拖车（游艇拖车、航空燃油拖车、牲畜拖车等）及特殊载具（救护车、轮椅、APC 装甲运兵车等）；仅保留 19 个原版字母数字型号代号（如 `V-STR`、`XLS`、`BMX`、`FR36`）。
  - **预设载具与整车外观**：改造 `menu/pages/vehicle/looks_page.cpp` 复用游戏官方中文车名，并补齐全部 **610 种** 预设外观、涂装与任务变体译名。
- **配套网页实时地图全汉化（Release 中的 `page.html`）**：
  - 完整汉化 `leonida-map v1.2.0` 前端界面、86 页网页修改器、**566/566 收集品/秘密** 与 **1,550/1,550 地图地名**。
  - 支持搜索框中英文双语检索。

## 快速安装（直接下载成品）

前往本仓库的 **[Releases 最新版本](https://github.com/AGame43/OpenLeonidaMenu-zh/releases/latest)** 下载：

### 1. 安装游戏内置修改器（`openleonidamenu.elf`）

任选一种加载方式（进入游戏前或进入故事模式后均可注入）：

- **DBsTools（端口 7788） / PS5 Payload Manager（端口 8084）**：
  上传 `openleonidamenu.elf` 到主机插件目录（如 `/data/pldmgr/payloads/local/openleonidamenu/openleonidamenu.elf`），在网页后台点击「启动」即可。
- **Payload 端口直接推送（端口 9021）**：
  使用任意 PS5 Payload 发送工具将 `openleonidamenu.elf` 推送至 `<PS5_IP>:9021`。

进入故事模式后屏幕左上角出现中文加载提示，按 **`R3 + 方向键右`** 打开/关闭菜单。

### 2. 安装网页地图中文界面（`page.html`，可选）

1. 先按上游 [ReSo72/leonida-map](https://github.com/ReSo72/leonida-map) 安装并运行 `leonida-map v1.2.0`（浏览器访问 `http://<PS5_IP>:8113/`）。
2. 在游戏内置菜单中进入 **`设置 → 允许外部应用`** 并开启。
3. 将 Release 中的 `page.html` 通过 FTP 或 Web File Manager 上传至 PS5 的：
   ```text
   /data/leonida-web/page.html
   ```
4. 刷新浏览器 `http://<PS5_IP>:8113/` 即可即时生效（无需重启游戏或插件）。

## 常用按键

| 按键 | 功能 |
|---|---|
| `R3 + 方向键右` | 打开 / 关闭内置菜单 |
| `R3 + 方向键左` | 快捷轮盘（按住方向键左，右摇杆选定，松开生效；`L1`/`R1` 翻页，`○` 取消） |
| `方向键 上 / 下` | 移动光标 |
| `方向键 左 / 右` | 调整数值 / 切换选项 |
| `×` / `○` | 确认 / 返回 |
| `△` | 添加或移出快捷访问 / 快捷键 / 快捷轮盘 / 页面置顶 |
| `L1` / `R1` | 分类模式下切换主菜单大类 |
| `R3` | 搜索当前页及子菜单项 |

## 从源码编译

需要 Linux / WSL2 环境、`clang` 18+、`ld.lld`、`llvm-objcopy`、`llvm-nm`、Python 3.9+，以及已安装到 `/opt/ps5-payload-sdk` 的最新 [ps5-payload-dev/sdk](https://github.com/ps5-payload-dev/sdk)（若需兼容 PS5 14.00~14.42，请确保使用 `sdk` `master` 分支编译的 `crt1.o`）。

```sh
make test                         # 在本机运行单元测试
make release                      # 生成发布版 ELF（位于 build/release/）
make deploy PS5_HOST=<PS5_IP>     # 编译并直接推送到 PS5 9021 端口
```

## 目录与修改说明

相较上游 `OpenLeonidaMenu v0.7.0-menu`（`e3912cf`），核心改动仅涉及以下文件：

- `base/core/include/core/i18n.hpp`、`base/core/src/i18n.cpp`：显示层简体中文查表与动态片段拼接逻辑（支持 `A > B` 面包屑、`(N)` 计数、`A - B` 涂装后缀、`Style N` 等）。
- `base/core/include/core/view.hpp`：适当扩大 UTF-8 中文显示缓冲区（`label[96]`、`value[112]`、`title[160]`）。
- `base/core/src/view.cpp`、`wheel.cpp`、`wheel_view.cpp`、`core.cpp`：接入显示层翻译与中文提示语。
- `menu/pages/vehicle/looks_page.cpp`：预设载具列表复用游戏内官方中文车名。
