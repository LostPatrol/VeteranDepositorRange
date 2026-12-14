# Veteran Depositor Range / 存矿老手范围

![Veteran Depositor Range](media/cover.png)

## Visualizes the damage reduction range of Veteran Depositor. 显示存矿老手范围

[mod.io](https://mod.io/g/drg/m/veteran-depositor-range) · [GitHub Releases](https://github.com/LostPatrol/VeteranDepositorRange/releases/latest)

在《深岩银河》任务中显示矿骡、采矿平台、移动精炼厂和空降舱周围的存矿老手减伤范围。范围随本地角色的特长等级变化，使用游戏自带的炮台电磁爆炸范围指示材质。重叠时只显示合并后的外轮廓，分开后各自恢复完整边界。

## 安装

1. 解压发布包，将 `VeteranDepositorRange_P.pak` 加入 MINT 并启用。升级时替换旧包。
2. 给当前角色装备存矿老手，进入任务。

仅在本地绘制。每位需要查看范围的玩家自行安装。精炼厂只显示一个以厂体为中心的范围。Mod 不改变实际减伤。

## 构建

Windows、UE 4.27.2、PowerShell 7.4+。运行 `./scripts/Build-Pak.ps1`，输出位于 `dist/`。

## 声明

非官方 Mod。原版材质由游戏运行时提供，游戏资产归原权利人所有。项目源码采用 MIT 许可。
