# Xiaomi 15 Pro (`haotian`) Display OC Module

![Version](https://img.shields.io/badge/version-v1.2-blue)
![Device](https://img.shields.io/badge/device-Xiaomi%2015%20Pro%20(haotian)-orange)
![Panel](https://img.shields.io/badge/panel-CSOT%20M9%201440×3200-purple)
![Root](https://img.shields.io/badge/root-KernelSU%20%7C%20Magisk%20%7C%20APatch-green)

基于内核模块（`.ko`）动态挂载的 **小米 15 Pro (`haotian`) 同机型多内核通用屏幕超频方案**：**不刷写 `dtbo`、不修改任何系统分区**，尾部静态追加 **`144Hz / 165Hz / 185Hz`**（完整保留 11 档原生模式与 LTPO），并从驱动底层根治高通 SM8750 跨 `1.500 Gbps` 切换灰条。

- **模块 ID**: `haotian_display_oc`
- **当前版本**: `v1.2` (`versionCode: 120`，提供 `fullspeed` 与 `unified` 双架构版本)
- **Author**: `GitHub:MoChara`
- **推荐搭配 WebUI 切频引擎**: [haotian_astra](https://github.com/INDEX1080/haotian_astra)（安装后自动平滑接管守护进程控制权，无冲突共存）

> [!CAUTION]
> **使用前重要声明**：
> 本模块仅在作者自用机型上实验并通过、达到日常使用程度（测试环境：**HyperOS `4.0.3`**，内核版本 **`6.6.118`**）。`v1.1` 已解决息屏状态下的花屏问题，但**仍有偶发的花屏现象（不影响日用）**；其他用户在刷入或使用前，请务必提前做好完整数据备份与救砖措施（如确认安全模式 / KernelSU 禁用模块 / `boot` 恢复方案）。
>
> *ps. 如果有人有解决方法请求指导 qwq*

---

> [!NOTE]
> **维护状态提示**：如无底层修改或可解决的 Bug 出现，本仓库将不再进行更新，待作者能力上升后再继续修复现存顽固 Bug。

## 目标硬件与兼容性

| 项目 | 说明 |
| :--- | :--- |
| **机型 / 面板** | Xiaomi 15 Pro (`haotian`) / CSOT M9 (`mdss_dsi_o2_42_02_0a_dsc_cmd`, `1440×3200`) |
| **内核兼容性** | **同机型多内核自动适配**（支持官方各版本 GKI OTA 内核及主流第三方 KSU/GKI 内核；安装时预适配，后续更换/升级内核在 `post-fs-data` 自动重适配，无需重刷模块） |
| **Root 方案** | KernelSU / Magisk / APatch（支持 NoMount / OverlayFS，内置 `mount -o bind` 兜底挂载显示与触控配置） |

---

## 刷新率与逐档 1:1 线性硬件时脉（最新源码架构）

尾部静态追加 `144 / 165 / 185Hz` 3 档超频模式（共 **14 档**，完整保留 11 档原厂模式与全 LTPO 槽位，移除冗余 `132Hz`），严格按 `src_clk * tgt_fps / 120` 线性计算并等比缩放 Porch、传输时间窗口与原厂 DT 14 字节 D-PHY 时序：

| 档位 | DSI Bit Clock | 传输模式 / 说明 |
| :--- | :--- | :--- |
| **原生 11 档**（`24/30/40/60/90/120Hz` + 全 LTPO） | `1286.0 MHz`（原厂） | 100% 完整保留原厂模式与时脉，保证 `60→1Hz` AOD LTPO 与 `120→30Hz` 阅读 LTPO 满血不掉帧 |
| **144Hz** | `~1543.2 MHz` | 逐档线性时钟（实测 `~144.6Hz`）+ Porch/D-PHY 等比缩放 + `mdp_tt=6458μs > dsi_tt=6029μs` |
| **165Hz** | `~1768.25 MHz` | 逐档线性时钟（实测 `~165.7Hz`）+ Porch/D-PHY 等比缩放 + `mdp_tt=5636μs > dsi_tt=5262μs` |
| **185Hz** | `~1982.6 MHz` | 逐档线性时钟（实测 `~185+Hz`）+ Porch/D-PHY 等比缩放 + `mdp_tt=5027μs > dsi_tt=4693μs` |

---

## 核心技术特性

1. **同机型多内核自动适配 & `.data` 原地可配调校（[haotian_ko_patcher.c](tools/haotian_ko_patcher.c)）**
   - 原生 ARM64 C 二进制（无外部依赖，耗时 `<20ms`），自动提取并动态修补 `vermagic`、全部 9 个 `__versions` CRC、`struct module` 布局与全部 KCFI 校验值（`init_module` / `cleanup_module` / `dsi_phy_hw_v7_2_enable` / `dsi_phy_hw_v7_2_commit_phy_timing`），并支持原地写入 `haotian_oc_cfg` 4 项调校开关（`porch_scale` / `transfer_time_scale` / `recalc_min_dsi_clk` / `phy_timing_scale`）。
   - 内核模块全程启用 `-mgeneral-regs-only`（零浮点/NEON 指令），精准维持 8 个白名单外部符号，遇到不兼容驱动时安全跳过加载。

2. **SM8750 DSI PHY v7.2 `1.500 Gbps` 实时校准同步（彻底根治 `144→120/90/60Hz` 跨阈值向下滚动灰条）**
   - 定位并修复高通原厂 `msm_drm` 在动态切档时未同步 `phy->cfg.bit_clk_rate (+0x2c8)` 与 `0xf4/0xf8/0x10c` 的驱动缺陷：
   - 极轻量挂钩 `phy0->hw.ops.enable` 与 `commit_phy_timing`（零 PHY 断电重启、不改时钟、`rmmod` 加锁无损还原），在切档与空闲唤醒时实时同步 `bit_clk_rate` 并按原厂公式翻转 `0x10c/0x0ec/0x0f4/0x0f8`（`>1.5G → 0x00/0x88/0x03/0x3c`；`<=1.5G → 0x01/0x88/0x3c/0x38`），彻底消除跨 `1.500G` 灰条。

3. **HyperOS `tp-idle` 压制 & WebUI 底层调校联动**
   - `post-fs-data.sh` 默认注入非持久 `resetprop -n` 压制属性（首启自动备份原值）；`oc_ctl.sh` 提供 `tuning-get` / `tuning-set` 接口，可直接由 [haotian_astra](https://github.com/INDEX1080/haotian_astra) WebUI 可视化控制全部 5 项底层开关。

4. **DRM 元数据 1:1 同步重建 & 144/165/185Hz VSync 相位校准**
   - 加载/卸载 KO 时同步刷新 `sde_connector_fill_modes` 与小米 `mi_mode_info` DRM blob 属性，同步补齐 `haotian.xml`、`thermallevel_to_fps.xml`（level 1-2 → `185`）与 `advanced_sf_offsets.xml`（`144/165/185Hz` VSync 相位）。

5. **分档触控采样率联动（消除高刷滑动拍频抖动）**
   - 禁用 `/odm/etc/touch/dynamicrate.json` 日常 68/135Hz 降采样，防止 `touchfeature-service` 覆盖；
   - 守护进程通过 `/dev/xiaomi-touch` 零派生 `ioctl`（`mode=1011`）联动 Synaptics TCM2 报点率：**`<=144Hz → 240Hz`，`>=165Hz → 300Hz`**，息屏唤醒后自动重设。

6. **零轮询内核事件驱动分档 LTPO（[haotian_ltpo_tierd.c](daemon/haotian_ltpo_tierd.c)）**
   - 直接订阅 `/dev/mi_display/disp_feature` 内核 `DISP_EVENT_FPS` / `DISP_EVENT_POWER` 中断与配置 `inotify`（50ms 防抖），稳态 `poll(timeout = -1)` **0.00% CPU、0 唤醒/秒**；支持 `tier` / `hb` / `off` / `on` 四种策略与首启健康检查防卡机。

---

## 快速安装

1. 前往 [Releases](https://github.com/INDEX1080/haotian_display/releases) 按需下载 `haotian_display_oc_v1.2_fullspeed.zip`（分档满血版）或 `haotian_display_oc_v1.2_unified.zip`（统一高频零灰条版）。
2. 在 **KernelSU / Magisk / APatch** 管理器中刷入，或通过命令行安装：
   ```bash
   su -c "/data/adb/ksud module install /path/to/haotian_display_oc_v1.2_unified.zip"
   ```
3. 重启设备生效（如需可视化 WebUI 档位切换与单应用规则，推荐搭配安装 [haotian_astra](https://github.com/INDEX1080/haotian_astra)）。

---

## 运行时管理命令

```bash
# 查看运行状态（刷新率、LTPO、触控采样率、VSync、内核适配指纹）
su -c "sh /data/adb/modules/haotian_display_oc/oc_ctl.sh status"

# 手动重新适配当前内核（换内核重启时会自动执行）
su -c "sh /data/adb/modules/haotian_display_oc/oc_ctl.sh repatch"

# 切换 LTPO 策略（默认 tier）
su -c "sh /data/adb/modules/haotian_display_oc/oc_ctl.sh ltpo-tier"  # 132/144/165Hz 关 LTPO
su -c "sh /data/adb/modules/haotian_display_oc/oc_ctl.sh ltpo-hb"    # 仅 144/165Hz 关 LTPO（132Hz 保留 LTPO 省电）
su -c "sh /data/adb/modules/haotian_display_oc/oc_ctl.sh ltpo-off"   # 全局关 LTPO
su -c "sh /data/adb/modules/haotian_display_oc/oc_ctl.sh ltpo-on"    # 全局原厂 LTPO

# 切换触控采样率策略（默认 auto）
su -c "sh /data/adb/modules/haotian_display_oc/oc_ctl.sh touch-auto"  # <=144Hz 用 240Hz，165Hz 用 300Hz
su -c "sh /data/adb/modules/haotian_display_oc/oc_ctl.sh touch-240"   # 全局 240Hz
su -c "sh /data/adb/modules/haotian_display_oc/oc_ctl.sh touch-300"   # 全局 300Hz
su -c "sh /data/adb/modules/haotian_display_oc/oc_ctl.sh touch-stock" # 恢复原厂动态采样（重启生效）

# 禁用/启用下次开机加载（也可在 KernelSU 管理器直接点击模块 Action 按钮）
su -c "sh /data/adb/modules/haotian_display_oc/oc_ctl.sh disable"
su -c "sh /data/adb/modules/haotian_display_oc/oc_ctl.sh enable"
```

---

## 从源码构建

在 ARM64 Android 环境（如 Termux，需安装 `clang`、`lld`、`python3`）执行：

```bash
bash ./build.sh            # 同时构建 fullspeed 与 unified 双版本
# 或单独构建：bash ./build.sh fullspeed | bash ./build.sh unified
# 构建产物输出至 dist/haotian_display_oc_v1.2_{fullspeed,unified}.zip
```

---

## 目录结构

```text
haotian_display/
├── README.md                          # 项目说明
├── build.sh                           # 一键编译 KO + 守护进程 + 多内核适配工具并打包 KSU 模块
├── kernel/
│   ├── haotian_disp_oc.c              # 内核模块源码（全超频档位 +2/+2/+3Hz 余量 + ULPS+Clamp 保护跨 1.5G PHY 重校准）
│   └── haotian_disp_oc_meta.S         # 模块元数据（可原地修补 vermagic / __this_module / KCFI 跳板）
├── daemon/
│   └── haotian_ltpo_tierd.c           # 零轮询内核事件驱动分档 LTPO + 触控采样率联动守护进程
├── overlay/
│   ├── haotian.xml                    # 原厂 device_features 基准模板
│   ├── thermallevel_to_fps.xml        # 原厂温控帧率映射基准模板
│   ├── advanced_sf_offsets.xml        # 原厂 SF VSync 相位配置基准模板
│   └── dynamicrate.json               # 原厂触控动态采样配置基准模板
└── tools/
    ├── haotian_ko_patcher.c           # 原生 ARM64 多内核 ELF64 ABI 自动适配工具
    ├── build_ksu_module.py            # KernelSU 模块打包脚本（输出 v1.2 fullspeed/unified zip）
    ├── diff_dtbo.py                   # DTBO FDT 解析与面板时序对比工具
    └── analyze_msm_drm.py             # msm_drm.ko 结构偏移与符号分析脚本
```

---

## 免责声明

- 本模块仅在作者自用小米 15 Pro（`haotian`，HyperOS `4.0.3` / 内核 `6.6.118`）上实验验证并达到日用程度；`v1.1` 已解决息屏状态下的花屏问题，但**仍有偶发的花屏现象（不影响日用）**。
- 屏幕超频涉及显示硬件时序与内核模块动态加载，尽管本方案不刷写 `dtbo` 且内置异常重启自动跳过保护，不同系统版本、内核或硬件个体仍可能出现兼容性异常甚至无法开机。
- **其他人在使用前请务必做好完整备份与救砖准备**，使用本模块所产生的任何风险均由使用者自行承担。
- *ps. 如果有人有偶发花屏的解决方法，欢迎提 Issue / PR 指导 qwq*
