# CanalOnHills

《文明 VI》风云变幻（Gathering Storm）的 Windows x64 DLL 模组，允许在丘陵上建造运河区域和巴拿马运河奇观。其他选址条件仍然生效。

## 使用与兼容性

- 需要 Steam 版游戏及风云变幻扩展包。请保留原有创意工坊模组的目录结构，代理 DLL 在首次创建游戏上下文时，根据游戏主程序的位置加载原版 GameCore。
- 更新时请先退出游戏，备份并替换模组中的 DLL。请勿覆盖游戏安装目录中的原版 DLL。
- 与其他代理同一 GameCore 的 DLL 模组可能冲突。

## 更新适配

模组在原版 GameCore 的 `.text` 段中扫描两处丘陵检查的指令特征。两处特征必须各自唯一，且调用同一函数。写入前会再次核对原始指令。

代码位置变化时无需手动调整偏移量。如果游戏更新改变了指令特征，校验失败会跳过两处修改。可通过 Windows 调试输出中的 `[CanalMod]` 查看结果。

## 使用 Visual Studio 2022 构建

1. 安装「使用 C++ 的桌面开发」工作负载，包含 MSVC v143 和 Windows SDK。
2. 打开 `CanalOnHills.sln`，将解决方案配置设为 `Release`，平台设为 `x64`。
3. 选择「生成 → 生成解决方案」，或按 `Ctrl+Shift+B`。

生成的 DLL 位于 `x64\Release\CanalOnHills.dll`。

## 许可与致谢

项目采用 [GNU AGPL v3](LICENSE.txt)。部分代码源自 [CivilizationVI_CommunityExtension](https://github.com/Wild-W/CivilizationVI_CommunityExtension)。

本项目为独立、非商业的开源作品，仅用于教学与模组研究。《文明 VI》及相关知识产权归 Firaxis Games、2K Games 等原权利人所有。仓库不包含游戏原版二进制文件，请使用合法购买的游戏副本。
