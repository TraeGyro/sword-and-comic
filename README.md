# SWORD AND COMIC（忍者对战 C 版）

> 用 C 语言 + SDL2 从零开发的 2D 忍者对战格斗游戏，支持本地双人同屏对战。
> 大一 C 语言学习项目，由 Scratch 版《忍者对战》移植而来，持续更新中。

## 游戏特色

- 🥷 六名角色，各具专属技能与帧动画特效
- 🕹️ 本地双人对战（同屏同键盘）
- ⏱️ 60 秒限时对决、KO 慢放、胜利结算画面
- 🧰 道具系统：血瓶回血、钥匙收集、投掷武器
- 🔤 自绘中文字库，游戏内全中文界面（含 5 页内置规则说明）

## 角色与技能

| 角色 | 技能 |
| --- | --- |
| 波风水门 | 飞雷神・二段 |
| 罗小黑 | 空间系瞬移 |
| 宇智波带土 | 神威・虚化 |
| 迪奥布兰度 | 替身・世界 |
| 艾伦耶格尔 | 坐标之力 |
| 鲁迪乌斯 | 傲慢的水龙王 |

## 操作说明

| 动作 | 玩家 1 | 玩家 2 |
| --- | --- | --- |
| 左右移动 | A / D | ← / → |
| 跳跃 | W | ↑ |
| 二段跳 | X | 空格 |
| 攻击 | S | ↓ |
| 技能 | G | 1（小键盘 1） |

- 确认：S / ↓　返回：R（选人界面返回标题）

## 运行

直接运行根目录的 `SWORD AND COMIC.exe`（`SDL2.dll`、`SDL2_image.dll` 和 `assets` 文件夹需与 exe 在同一目录）。

## 编译

- 环境：Windows + Visual Studio 2022
- 打开 `源代码/SWORD AND COMIC.sln` 直接生成
- SDL2 / SDL2_image 依赖已随仓库附带（`源代码/third_party/`），无需额外安装

## 目录结构

```
SWORD AND COMIC/
├─ assets/                游戏素材（角色、特效、图标、背景、音效）
├─ 源代码/
│  ├─ src/                C 源码（main.c / game.h / sprites.c / audio.c / cn_font.h）
│  ├─ third_party/        SDL2 与 SDL2_image 依赖
│  └─ SWORD AND COMIC.sln Visual Studio 工程
├─ SWORD AND COMIC.exe    已编译好的游戏
├─ SDL2.dll / SDL2_image.dll
└─ README.txt
```

## 更新日志

- 2026-12-17　项目首次上传 GitHub

## 许可

同人致敬作品，仅供学习交流。