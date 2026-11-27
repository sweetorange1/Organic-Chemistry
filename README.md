<h1 align="center">Organic Chemistry</h1>

<p align="center"><strong>分子即音色 · 用化学键合成声音</strong></p>

<p align="center">
  <em>Molecule as preset — build a molecule, hear its sound.</em>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/version-1.4.0-2A2A28" alt="Version">
  <img src="https://img.shields.io/badge/platform-Windows%20%7C%20macOS-lightgrey" alt="Platform">
  <img src="https://img.shields.io/badge/framework-JUCE%208.0.12-orange" alt="JUCE">
  <img src="https://img.shields.io/badge/license-GPL--3.0-blue" alt="License">
</p>

<p align="center">
  <code>C · O · N · S · P + X (F / Cl / Br / I) → Bell 母体底色 · 卤素定向效果 · 实时示波</code><br>
  <code>分子即预设 · 42 种常见分子 · 99 种常用名识别</code>
</p>

---

## 概述 / Overview

**Organic Chemistry** 是一款把有机化学的成键规则编码进 UI 的 Bell 音色合成器。你在界面里“搭建分子”，母体结构的确定性哈希实时生成钟声底色，四类卤素取代则驱动各自定向效果——**分子即预设**。

> **中文**：一款以分子结构编辑器作为主交互界面的 Bell 音色合成器。用户拖拽原子、成键、切换键级，并用 `X / Halogens` 扇形轮盘在碳上引入 F / Cl / Br / I 取代基；母体拓扑决定钟声核心与 33 项合成参数，四类卤素分别叠加梳状共振、2:1 谐波环调、饱和失真与三声部合唱，画布分子同步随实时输出音频呼吸并展现卤素专属动效。
>
> **English**: A bell synthesiser whose primary interface is a molecular structure editor. Place C/O/N/S/P atoms, form and cycle bonds, and substitute carbon-bound hydrogens with F/Cl/Br/I via the radial halogen wheel; the parent skeleton deterministically shapes 33 bell synth parameters while each halogen drives a dedicated effect (comb, 2:1 ring mod, saturation, chorus), paired with live audio-reactive breathing and halogen visual auras.

> 分类 Category：Synth / Instrument ｜ 插件代码 Plug-in Code：`CE01`（产品名 `ChemE-Organic Chemistry`） ｜ 厂商 Vendor：iisaacbeats.cn

---

## 预览 / Preview

<p align="center">
  <img src="readme_1.png" alt="Organic Chemistry — Iodobenzene" width="49%">
  <img src="readme_2.png" alt="Organic Chemistry — Caffeine" width="49%">
</p>

<p align="center">
  <code>左：碘苯 · 含碘芳香环 ░ 右：咖啡因 · 四氮杂环，多环稠合</code><br>
  <em>left: iodobenzene, an iodinated arene — right: caffeine, a four-nitrogen heterocycle.</em>
</p>

---

## 功能模块 / Modules

| 模块 / Module | 功能描述 / Description |
|------|---------|
| **分子编辑器 Molecule editor** | C / O / N / S / P 五种骨架元素 + `X / Halogens` 四卤素扇形轮盘（F / Cl / Br / I 合法 C–X 取代），拖拽放原子/成键、右键删除或断键、点击键循环单/双/三键，受价键约束、自动补氢，画布随输出音频呼吸缩放并显示卤素专属动效。<br>*C/O/N/S/P skeleton plus radial F/Cl/Br/I halogen wheel, drag-to-place/bond, right-click delete/break, click to cycle bond order, valence-checked with implicit H, audio-reactive breathing and halogen auras.* |
| **几何力场 Geometry** | VSEPR 键角力场：sp / sp² / sp³ 键角、按元素取实验值（C–S–C 99° 等）、环内多边形内角 + 环模板，分子呈现正确的锯齿与正多边形构象。<br>*VSEPR bond-angle force field with element-specific experimental angles and ring templates.* |
| **分子识别 Recognition** | Hill 分子式、分子量、凝聚式 / SMILES 结构式、99 种常见物质英文常用名（Benzene、Caffeine、Iodobenzene …）。<br>*Hill formula, molecular weight, condensed/SMILES structure, 99 common-name recognitions.* |
| **分子预设 Presets** | 42 种常见有机分子（含 8 种含卤分子），自绘 3 列卡片面板，`<` `>` 循环切换。<br>*42 common molecules (including 8 halogenated presets) in a self-drawn 3-column card picker.* |
| **Bell 音色与卤素映射 Bell & halogen engine** | 三正弦振荡器 Bell 引擎（母体 SMILES 确定性哈希映射 33 个 Bell 参数与波形），经低通滤波、多段压缩、合唱、延迟、混响、降采样与软削波；F（音高跟随梳状共振）、Cl（2:1 谐波环调）、Br（带响度补偿饱和）、I（三声部合唱）独立叠加且保留母体底色。<br>*Three-sine bell synth driven by parent SMILES hash (33 params), followed by dedicated pitch-tracked F comb, Cl 2:1 ring mod, Br saturation and I three-voice chorus without altering the parent identity.* |
| **反应包络与实时示波 Reaction ADSR & scope** | 底部 `MOLECULE / REACTION` 双页签提供独立 ADSR 旋钮（Temperature / Pressure / Yield / Mass，接入宿主自动化）；右上角实时示波器滚屏显示最近 512 样本输出波形。<br>*`MOLECULE / REACTION` tabs expose host-automatable ADSR knobs alongside a live 512-sample output oscilloscope.* |

---

## 技术栈 / Tech Stack

| 项目 / Item | 版本 / Version |
|------|------|
| 语言 Language | C++17 |
| 框架 Framework | [JUCE](https://juce.com) 8.0.12（FetchContent 自动拉取） |
| 构建 Build | CMake ≥ 3.22 |
| 化学计算 Chemistry | 全部自研（无外部化学库依赖）：VSEPR 键角、SSSR 环感知、Hückel 芳香性、21 个分子描述符 |

---

## 构建 / Build

```bash
# 克隆仓库 Clone
git clone https://github.com/sweetorange1/Organic-Chemistry.git
cd Organic-Chemistry
```

### Windows

```powershell
# 一键构建 VST3 + Standalone（Standalone 仅本地测试）并运行 OrganicChemistryBellTests 离线回归
.\build.ps1
```

产物位于 `cmake-build-ninja/OrganicChemistry_artefacts/Release/`（`VST3/ChemE-Organic Chemistry.vst3`、`Standalone/ChemE-Organic Chemistry.exe`）。分发给用户的是 `VST3`（macOS 另加 `AU`），`Standalone` 仅供本地测试。

### macOS

```bash
cmake -B cmake-build-release -DCMAKE_BUILD_TYPE=Release
cmake --build cmake-build-release --config Release
```

## 近期更新 / Recent changes

| 版本 | 变更 |
|------|------|
| **1.4.0** | **画布音频呼吸 + 四卤素专属动效 + 全量稳定加固（系列统一 v1.4.0）。** 新增无锁输出电平驱动画布分子呼吸缩放与中心微光；F/Cl/Br/I 四类卤素拥有专属画布动效；修复氢原子 `H` 标签偶发闪烁；加固相位回绕、效果延迟线读取与非有限输出保护，补充全部 42 预设与 44.1–96 kHz 单双声道压测。 |
| **1.2.1** | 右上角波形预览改为实时输出示波器（512 样本环形缓冲，60 Hz 实时滚动）。 |
| **1.2.0** | 卤素效果重调（F 跟随音高梳状共振、Cl 2:1 谐波环调、Br 响度补偿饱和、I 三声部合唱）、半圆扇形卤素轮盘与 8 个含卤预设。 |
| **1.1.3** | 全界面英文悬停提示；全系列统一更名为 `ChemE-Organic Chemistry`（Plugin Code `CE01`）。 |

## 打包安装器 / Packaging

本插件不再单独打包，随 **iisaacbeats Science Series** 系列安装包（同时包含 ChemE-Organic Chemistry / ChemE-Entropy / ChemE-Transcription 三款）统一分发。打包脚本位于工作区根目录：

- Windows：`build_installer.bat` → `dist\ChemEPlugins_Setup_<ver>_x64.exe`
- macOS：`build_installer_mac.sh` → `dist\ChemEPlugins_Setup_<ver>_macOS.pkg / .dmg`

---

## 隐私说明 / Privacy

- **更新检查 Update check**：启动后异步请求 `iisaacbeats.cn` 一次（5s 超时，失败静默），仅在有新版本时弹窗提示。
  *Async check to `iisaacbeats.cn` on startup (5s timeout, silent on failure); prompts only when a new version exists.*
- **匿名遥测 Telemetry**：每日一次匿名的"界面打开"事件（无任何音频数据、无个人身份信息），客户端为随机 UUID。
  *Anonymous "ui opened" event once per day (no audio, no PII), random client UUID.*
- 停用遥测 Disable telemetry：启动前设置环境变量 `IISAAC_TELEMETRY_DISABLED=1`。
  *Set `IISAAC_TELEMETRY_DISABLED=1` before launch.*

---

## 许可 / License

本项目基于 [JUCE](https://juce.com) 框架，按 **GNU General Public License v3.0** 发布（详见 [LICENSE](LICENSE)）。JUCE 8 采用 GPL-3.0 / 商业双授权，本仓库以 GPL-3.0 条款分发。
*Released under the GNU GPL v3.0 (see [LICENSE](LICENSE)). JUCE 8 is dual-licensed (GPL-3.0 / commercial); this repository is distributed under GPL-3.0.*

| 组件 / Component | 许可 / License |
|------|------|
| JUCE 8 | GPL-3.0 / 商业双授权 GPL-3.0 / commercial dual |

## 赞助支持 / Support

全系插件永久免费开源，无付费墙、无功能阉割。如果它帮到了你的音乐制作，欢迎自愿支持开发：
All plugins are 100% free and open source. If this tool helped your music, voluntary support is always appreciated:

[![Ko-fi](https://img.shields.io/badge/Ko--fi-Support%20on%20Ko--fi-FF5E5B?style=flat-square&logo=ko-fi&logoColor=white)](https://ko-fi.com/iisaacbeats)
[![Website](https://img.shields.io/badge/Donate-WeChat%20%2F%20Alipay%20%2F%20TRC20-111111?style=flat-square)](https://iisaacbeats.cn/about.html)

---

<p align="center">
  <code>C1=CC=CC=C1 → 中空的奇次谐波 · 乒乓回声</code><br>
  <em>搭一个苯环，听它的环电流。</em><br>
  <em>Build a benzene ring and hear its ring current.</em><br><br>
  &copy; 2024-2026 iisaacbeats.cn
</p>
