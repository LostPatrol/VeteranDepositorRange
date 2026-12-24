# Veteran Depositor Range / 存矿老手范围

![Veteran Depositor Range](media/cover.png)

Equip Veteran Depositor to see the damage reduction range around Molly, the Mine Head, the On-site Refinery and Drop Pods. The radius follows your perk rank. Overlapping ranges share one outer outline.

In **Mod Hub → Veteran Depositor Range → Settings**, drag or type values to preview the line color, width, opacity and glow. Select **Apply and save** to update the current mission. Mod Hub is optional. Only players who want to see the outline need the mod.

[1.3.0 release notes / 更新日志](docs/changelog/1.3.0.md)

[mod.io](https://mod.io/g/drg/m/veteran-depositor-range) · [GitHub Releases](https://github.com/LostPatrol/VeteranDepositorRange/releases/latest)

在《深岩银河》任务中显示矿骡、采矿平台、移动精炼厂和空降舱周围的存矿老手减伤范围。范围随本地角色的特长等级变化。重叠时只显示合并后的外轮廓，分开后各自恢复完整边界。

## 安装

1. 解压发布包，将 `VeteranDepositorRange_P.pak` 加入 MINT 并启用。升级时替换旧包。
2. 给当前角色装备存矿老手，进入任务。

仅在本地绘制。每位需要查看范围的玩家自行安装。精炼厂只显示一个以厂体为中心的范围。Mod 不改变实际减伤。

## 调整范围线

安装 Mod Hub 后，打开 **Veteran Depositor Range → Settings**。左右拖动数值或直接输入，右侧圆环实时预览。点击 **应用并保存** 后，当前任务中的范围线也会更新。未安装 Mod Hub 仍可显示范围。

- 红、绿、蓝各为 0–255，线宽为 1–50 厘米，不透明度为 0–100%。
- 辉光宽度为 0–120 厘米，强度为 0–200%，衰减为 1–6。衰减越高，亮光越集中在线条附近。宽度或强度设为 0 可关闭辉光。

预览在深色背景上模拟样式，洞穴中看到的效果还会受地形、视角和曝光影响。

## 构建

Windows、UE 4.27.2、PowerShell 7.4+。运行 `./scripts/Build-Pak.ps1`，输出位于 `dist/`。首次构建从 [drg-mods](https://github.com/trumank/drg-mods) 获取并校验固定版本的 Mod Hub 接口。接口只用于构建。

## 声明

非官方 Mod。游戏资产归原权利人所有。项目源码采用 MIT 许可。
