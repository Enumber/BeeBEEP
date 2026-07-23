[English](MODIFICATIONS.md) · **中文**

# 修改说明

本项目是 **BeeBEEP 的修改版**，不是原版程序。

按 GNU GPL v3 第 5(a) 条要求，此文件记录修改者、修改时间与修改内容。

---

## 来源

| | |
|---|---|
| 原程序 | **BeeBEEP** — Copyright (C) 2010-2021 Marco Mastroddi |
| 原项目 | https://sourceforge.net/projects/beebeep/ |
| 历史参考 | https://github.com/Stkai/BeeBEEP（本仓库为 ENum 独立发布，非 GitHub fork 关系） |
| 许可证 | **GNU GPL v3**（未改条款；全文见 `COPYING`，原声明见 `COPYRIGHT.txt`） |
| 修改者 | **ENum**（GitHub: [Enumber](https://github.com/Enumber)） |
| 修改时间 | 2026-07-16 – 2026-07-21 |

**许可证保持 GPL-3 不变**，原作者版权声明全部保留。

---

## 改了什么

目标是给中文用户做**微信风格界面**，并修复若干窗口行为。

### 界面改版
- 菜单栏/工具栏收进右上角 **「+」**
- 底部四页签改为统一搜索框
- 连接/状态页改为未开聊天时的占位
- 个人状态进底栏；聊天头增加返回与选项
- 窄 480 / 宽 960 切换；气泡与输入区重做样式

### 窗口行为
- 宽→窄恢复原位置；禁止拖出屏幕；透明度；关闭三选

### 文字与多语言
- 标题省略号与 tooltip；新增中文串带英文 `tr()` 回退

### 程序内标注
- 关于对话框注明修改版；窗口标题带 `· ENum`；协议相关上游常量未改

### 其它
- 补全 `COPYING`；通知/遥测/备注名/自动更新/`--hidden` 等行为见英文版对应章节（内容一致）。
- 新增「自动夜间模式（跟随系统）」开关。

---

## 编译

```bash
cd src && qmake -o Makefile src.pro && make -j$(nproc)
```

需要 Qt 5。`plugins/` 下文字标记插件有上游 moc 问题，主程序不依赖它们。
