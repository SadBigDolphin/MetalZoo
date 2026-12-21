# Metal Zoo

Melancholy Dolphin · v0.1.3 · Windows x64 · VST3 / Standalone

**[下载 Windows x64 发行包](https://github.com/SadBigDolphin/MetalZoo/releases/download/v0.1.3/MetalZoo-0.1.3-Windows-x64.zip)** · [发行说明](https://github.com/SadBigDolphin/MetalZoo/releases/tag/v0.1.3) · [使用与构建手册](effect_plugins/MetalZoo/README.md)

Metal Zoo is a high-gain guitar distortion pedal for black metal and war metal, with dual-stage clipping, sweepable mids and six optional effects.

Metal Zoo 的双级削波和可扫频中频均衡受 BOSS MT-2 启发。从 Classic 开始，可以用 FROST 和 SWARM 把单轨轮拨铺成冷冽的声墙，或打开 WAR 和 BUNKER，让低音弦扫奏带上短促的空间回响。五只动物跟随拨弦力度演奏，踩下旁通时一起睡觉。

![Metal Zoo 的 Zoo Escape 预设和展开的 UNLEASH 面板](docs/Unleash.png)

## 安装与试听

1. 解压 ZIP。将整个 `Metal Zoo.vst3` 文件夹复制到 `C:\Program Files\Common Files\VST3\`，在 FL Studio 或其他 VST3 宿主中重新扫描。独立版可直接打开 `Metal Zoo.exe`。
2. 建议使用 **吉他 DI → Metal Zoo → 清音箱头 → 箱体**。插件本身不含音箱或箱体。先调低监听音量，用 LEVEL 匹配开启和旁通的响度。
3. 点击顶部预设名选择音色。UNLEASH 展开扩展效果，收起面板仍会保留这些处理。RESET FX 将六个扩展效果归零。

发行包中的 `MetalZoo.wav` 使用同一段合成拨弦对比六种声音，每段三秒，单独调整了响度，未加箱头或箱体。

| 起点 | 试听内容 | 听感 |
| --- | --- | --- |
| 0:00 | 干声 | 原始拨弦 |
| 0:03 | Classic | 只用主失真与均衡 |
| 0:06 | Frozen Forest | 清晰的拨片摩擦声和多层轮拨 |
| 0:09 | Basement 1993 | 带宽收窄、抖晃和量化颗粒 |
| 0:12 | Bestial Warfare | 低频饱和和密集的短反射 |
| 0:15 | Zoo Escape | 六个扩展效果同时开启 |

## 控制与兼容性

- 9 个预设。LOW、MIDDLE、HIGH 各可调 ±15 dB，MID FREQ 对数扫频范围为 200 Hz 至 5 kHz。
- UNLEASH 包含 FROST、SWARM、WAR、NECRO、FEEDBACK 和 BUNKER。详见[扩展效果说明](effect_plugins/MetalZoo/README.md#unleash)。
- 支持单声道、立体声和 [14 个自动化参数](effect_plugins/MetalZoo/parameters.json)。OFF、4x、8x 和旁通保持 65 个采样点延迟。默认使用 4x。
- 使用原创数字模型，未经实体 MT-2 逐台测量匹配。

## 从源码构建

准备 Visual Studio 2026 x64 C++ 工具和 CMake。将 [JUCE](https://github.com/juce-framework/JUCE) 源码放到仓库根目录的 `JUCE/` 文件夹，或在配置时用 `-DJUCE_SOURCE_DIR="D:/path/to/JUCE"` 指定目录。此版本使用 JUCE 9.0.7。

```powershell
./Enter-DevShell.ps1
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release --target MetalZoo_VST3 MetalZoo_Standalone --parallel 1 -- /nr:false
```

产物位于 `build/effect_plugins/MetalZoo/MetalZoo_artefacts/Release/`。测试目标及运行方式见[构建与验证](effect_plugins/MetalZoo/README.md#从源码构建与验证)。
