# Metal Zoo

**v0.1.3-r2** · 新实例的过采样默认 **Off**。需要减少混叠时，可手动选择 4× 或 8×。加载已有工程会恢复原有设置，切换档位不改变插件延迟。

Melancholy Dolphin · v0.1.3 · Windows x64 · VST3 / Standalone

Metal Zoo 是一款受 BOSS MT-2 启发的高增益吉他单块。建议将吉他 DI 送入 Metal Zoo，后接清音箱头和箱体模拟。插件本身不含箱头、箱体或噪声门。

## 开始演奏

- VST3 用户将整个 `Metal Zoo.vst3` 文件夹复制到宿主扫描路径，保留 Contents 目录。在 FL Studio 中重新扫描后，将 Metal Zoo 加载到吉他混音轨。
- 独立版直接打开 `Metal Zoo.exe`，在音频设置中选择声卡和吉他输入。先调低监听音量，确认输入输出路由后再解除输入静音。建议用耳机，让重拨峰值在 −12 dBFS 附近。
- 单击预设名打开列表，左右箭头逐个切换。切换预设保留 LEVEL、旁通和过采样。旋钮设置与预设不匹配时显示 Custom，工程保存的是各旋钮的实际值。
- 拖动旋钮调整，悬停查看数值，双击恢复默认。点击脚钉切换旁通。旁通时灯灭，乐队睡觉。演奏力度和 DIST 共同驱动动画。
- UNLEASH 展开右侧六个效果，收起后它们仍然生效。RESET FX 只把六个扩展旋钮归零。窗口可等比缩放。

## 主面板

先用 Classic 和中等 DIST 试听。用 LEVEL 配平旁通与开启时的响度。LOW 在约 105 Hz 处调整低频，HIGH 调整高频，MIDDLE 控制中频增益。三个旋钮均为 ±15 dB，中间位置为 0 dB。MID FREQ 以对数曲线扫过 200 Hz 至 5 kHz，中点为 1 kHz。可以先把 MIDDLE 调到 +5 dB，转动 MID FREQ 找到最突出的鼻音，再把 MIDDLE 调到负值削弱它。

过采样仅作用于主失真电路。默认 OFF，使用宿主采样率，保留较多高频混叠。4x 和 8x 减少混叠，增加运算量。各档与旁通均为 65 个采样点延迟，48 kHz 下约 1.35 ms。切换时会预热新通路并交叉淡化。宿主报告尾音为 2.5 秒。

## UNLEASH

| 旋钮 | 听感与用法 |
|---|---|
| FROST | 削薄低中频，突出约 3 kHz 的拨弦摩擦声。轮拨太扎耳时先收一点 HIGH。 |
| SWARM | 混入三层不同时间漂移和饱和程度的声部，增加快速轮拨的密度。 |
| WAR | 让更多低频进入失真级，增加不对称削波和电源下陷感。低调弦时可适量收 LOW。 |
| NECRO | 加入带宽限制、抖晃、过载和量化颗粒，模拟地下录音。没有持续底噪。 |
| FEEDBACK | 用两条有衰减的固定调谐共振回路产生泛音啸叫，带幅度限制。长音可先试 40%。 |
| BUNKER | 混入 6.7 至 41.7 毫秒的多次短反射，回声经过滤波和饱和。 |

Classic 关闭全部扩展。Norwegian Winter 和 Frozen Forest 适合黑金属轮拨。Basement 1993 偏向粗糙的 Demo 录音。Bestial Warfare 与 Nuclear Desecration 突出低频和互调失真。Plague of Locusts 加强虫群与啸叫。Funeral Blizzard 加入暗色空间。Zoo Escape 同时开启六种效果。

## 试听与实现

`MetalZoo.wav` 每三秒重复同一段合成拨弦，顺序为干声、Classic、Frozen Forest、Basement 1993、Bestial Warfare、Zoo Escape。各段单独调整了响度，未加音箱或箱体。

使用原创数字模型，未经实体 MT-2 逐台测量匹配。失真前有中频提升，随后是运放限幅、交流耦合和硅二极管削波，失真后经过固定双峰塑形与主动均衡。设计参考 [BOSS 产品介绍](https://www.boss.info/global/products/mt-2/features/)和 [Electric Druid 分析](https://electricdruid.net/boss-mt-2-metal-zone-pedal-analysis/)。14 个参数的 ID、宿主名称、范围和归一化曲线见 [parameters.json](parameters.json)。

## 从源码构建与验证

安装 Visual Studio 2026 的 x64 C++ 和 CMake 工具，将 [JUCE](https://github.com/juce-framework/JUCE) 源码放在仓库根目录的 `JUCE/`。本版使用 JUCE 9.0.7。已有其他位置的 JUCE 时，在配置命令中添加 `-DJUCE_SOURCE_DIR="D:/path/to/JUCE"`。从仓库根目录在同一个 PowerShell 会话运行以下命令。

```powershell
./Enter-DevShell.ps1
cmake -S . -B build -G "Visual Studio 18 2026" -A x64 -DMETAL_ZOO_TESTS=ON
cmake --build build --config Release --target MetalZoo_VST3 MetalZoo_Standalone MetalZooChecks MetalZooHost --parallel 1 -- /nr:false
& '.\build\effect_plugins\MetalZoo\Release\MetalZooChecks.exe'
& '.\build\effect_plugins\MetalZoo\MetalZooHost_artefacts\Release\MetalZooHost.exe' 'build\effect_plugins\MetalZoo\MetalZoo_artefacts\Release\VST3\Metal Zoo.vst3'
```

产物在 `build/effect_plugins/MetalZoo/MetalZoo_artefacts/Release/`。Checks 在 `build/effect_plugins/MetalZoo/` 生成 PNG 和 WAV，检查参数清单、状态往返、实例隔离、分块一致性、EQ、削波混叠、尾音、旁通、预设和编辑器恢复。Host 使用 JUCE 扫描和加载实际 VST3，验证自动化、工程状态及 44.1、48、96 kHz 下的单声道和立体声处理。尚未在 FL Studio 中实测。
