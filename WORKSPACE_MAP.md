# 仓库目录说明（WORKSPACE_MAP.md）

> 最后更新：2026-11-29

## 一、 仓库目录结构

```text
stm51-keshe/
├── .gitignore                                 # Git 忽略规则配置
├── README.md                                  # 项目总览、硬件准备与 Keil 编译烧录说明
├── WORKSPACE_MAP.md                           # 本文件：仓库目录与关键文件说明
├── 开发板实物主板图.jpg                       # 鹿小班-开天 51 开发板主板丝印与标配清单
├── 套件外设实物图（LCD1602马达遥控器等）.jpg  # 套件外设实物图
├── A2开发板原理图.pdf                         # 开发板完整硬件原理图
├── docs/                                      # 项目技术文档
│   ├── HARDWARE_AND_INTERFACE_SPEC.md         # 引脚分配、定时器、P0 三显仲裁与接口规范
│   └── TEST_CHECKLIST.md                      # 实板逐功能测试验收清单
├── firmware/                                  # 主固件 Keil C51 模块化工程
│   ├── C4Terminal.uvproj / .uvopt             # 主工程文件
│   ├── Objects/C4Terminal.hex                 # 可直接烧录的成品固件（STC89C52RC @ 11.0592MHz）
│   ├── USER_GUIDE.md                          # 全现象实操说明书与故障定位指南
│   └── src/                                   # config/、drivers/、app/、main.c
└── firmware_selftest/                         # 5 合 1 硬件单项自检工程（复用 firmware 驱动）
    ├── SelfTest.uvproj / .uvopt               # 自检工程文件
    ├── Objects/SelfTest.hex                   # 硬件隔离自检成品固件
    └── src/                                   # App_SelfTest.c/h、main.c
```

## 二、 关键文件功能索引

| 路径 | 功能说明 |
| :--- | :--- |
| `.gitignore` | Git 忽略规则配置 |
| `README.md` | 系统功能介绍、硬件准备与 Keil 编译烧录指南 |
| `WORKSPACE_MAP.md` | 仓库目录结构与关键文件索引 |
| `A2开发板原理图.pdf` | 开发板完整硬件电路原理图 |
| `docs/HARDWARE_AND_INTERFACE_SPEC.md` | 硬件引脚分配、定时器规划与模块接口规范 |
| `docs/TEST_CHECKLIST.md` | 实板逐功能测试验收清单 |
| `firmware/` | 主固件 Keil C51 模块化工程、操作说明书与成品 `C4Terminal.hex` |
| `firmware_selftest/` | 独立 5 合 1 硬件单项自检工程与成品 `SelfTest.hex` |
