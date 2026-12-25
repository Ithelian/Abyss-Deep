# 来源与发布说明

- 硬件工程、板载控制台、音频与基础字库源自 [Ithelian/CyberAquarium](https://github.com/Ithelian/CyberAquarium/tree/402ffb4a74142c388a68a0ac49b05eaf06366f3a)，基准提交为 `402ffb4a74142c388a68a0ac49b05eaf06366f3a`。该提交的目录树中未找到项目级 LICENSE 文件。请在公开再分发前自行确认相关权利与许可。
- 上游的鱼缸行为代码还引用了 [PanXingcheng01/cyber-aquarium](https://github.com/PanXingcheng01/cyber-aquarium)。ES8311 驱动保留其原有的 Espressif 版权及 SPDX 标记。依赖库按各自许可使用。
- 新增部分涵盖深海生物与场景、信息页面、传输优化、新版板载控制台和独立网页预览。本仓库未替上游或第三方指定新的许可证。生成的界面图块由 macOS 文字渲染工具按限定的界面内容生成，仓库不包含系统字体文件。
- `tools/prepare.py` 仅在本地组装工程。原始音频、整套上游源码、预编译固件、设备备份、私有配置和本机工具链均未随仓库提供。请勿将本地生成的 Firmware、串口日志或设备镜像提交至远端。

## 增量文件

`tools/manifest.json` 按目标路径记录输入、输出的 SHA-256。新增源码来自 `overlay/`。已有文件从上游指定提交读取，应用 `changes/` 中的 JSON 行修改。每个区段的 start 为原文零基行号，remove 为删除行数，insert 为插入内容。基础字库的长数组先按每行 20 个值重新排版。修改固件后，请保留工作目录中的本地编辑，更新对应的增量和清单后再提交。使用全新输出目录验证修改，避免把本地编辑覆盖掉。
