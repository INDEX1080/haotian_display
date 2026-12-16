## v1.2

- **单源码双架构分种类构建（`HAOTIAN_OC_UNIFIED=0|1`）**，一个 Release 同时提供两种风味：
  - **`fullspeed`（分档满血版 `haotian_display_oc_v1.2_fullspeed.zip`）**：保留原生 8 档 `1286.0M` 真满血 `60.16Hz / 120.21Hz` + 超频 3 档 `+2/+2/+3Hz` 余量（`132@1436.8M` / `144@1564.8M` / `165@1801.6M`）+ `ULPS+Clamp` 跨 `1.5G` PHY 重校准。
  - **`unified`（统一高频零灰条版 `haotian_display_oc_v1.2_unified.zip`）**：将原生 8 档 + `132/144Hz` 共 **10 档**统一挂载于 `1564.80 MHz`（`HB > 1.5G` 整数分频 `VCO=3129.6M`），`165Hz` 维持 `1801.60 MHz`；日用 `144Hz (~146Hz)` 与游戏 `165Hz (~168Hz)` 双满血，且 **`144 ↔ 120 ↔ 60 ↔ 锁屏 / 全屏 AOD / 解锁` 全程 0 换频、彻底 0 灰条**（代价为原生 `120Hz` 拍频约 `~107Hz`、`60Hz` 约 `~50Hz`）。
- **工具链与状态显示强化**：`build.sh` 支持 `bash build.sh [all|fullspeed|unified]` 并内置零 FP/NEON 审计；`state/oc_profile` 与 `oc_ctl.sh status` 清楚标示当前时钟架构类型；双版本各自独立 `updateJson` 通道（`update_fullspeed.json` / `update_unified.json`）。

## v1.1

- **全超频档位预留 `+2 / +2 / +3 Hz` 硬件余量**：保留原生 8 档 `1286.0M` 与 `132/144/165Hz` 兼容性，基于实测斜率 `10.718 MHz/Hz` 调整为 `132Hz @ 1436.8M (~134.05Hz)`、`144Hz @ 1564.8M (~146.00Hz)`、`165Hz @ 1801.6M (~168.09Hz)`，消除 Scene `143.9 / 164.9` 封顶
- **跨 `1.5Gbps` 重校准补齐高通原生硬件钳位（Clamp）保护**：动态解析 `dsi_ctrl_set_clamp_state` 与 `dsi_phy_set_clamp_state`，100% 对齐 SM8750 Idle PC 硬件保护序列；同频段切换维持零 PHY 复位
- 优化刷新率切换逻辑与时钟帧，解决了息屏状态下的花屏问题，但仍有偶发的花屏现象，不影响日用
- ps. 如果有人有解决方法请求指导 qwq

## v1.0

> **声明**：本模块仅在作者自用机型实验并达到日用程度（OS 版本 `4.0.3`，内核 `6.6.118`），使用前请做好备份与救砖措施。

- 不刷写 `dtbo` / 不改系统分区，动态加载 `.ko` 解锁 `132 / 144 / 165Hz`
- 内置原生 ARM64 `haotian_ko_patcher`，支持同机型多内核自动适配
- 全档位 1:1 精确硬件时脉 + PLL 关断窗口 SM8750 DSI PHY v7.2 实时重校准
- 同步重建 DRM 元数据、132/165Hz VSync 相位校准、240/300Hz 触控联动与零轮询分档 LTPO 守护进程
- 支持 KernelSU 在线更新检查
