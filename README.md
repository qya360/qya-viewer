# qya-viewer

`qya-viewer` 是面向 Windows 桌面应用的自绘 UI 组件库，提供窗口、布局、渲染、主题和常用控件，可作为独立 CMake 项目编译。

## 模块组成

| 模块 | 说明 |
| --- | --- |
| `base` | 基础类型、几何与事件定义 |
| `theme` | 颜色、字体与主题管理 |
| `render` | GDI+ 绘制封装与离屏渲染 |
| `layout` | 布局管理器与尺寸计算 |
| `window` | 窗口创建、消息循环与输入处理 |
| `controls` | 基础、表单、数据、导航与反馈控件 |
| `ext` | 扩展控件与复合组件 |

## 系统要求

- Windows 10 / Windows 11（64 位）
- CMake 3.24 及以上
- Visual Studio 2022

## 构建

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

构建产物位于 `build/bin/Release/`。

## 测试

```powershell
ctest --test-dir build -C Release --output-on-failure
```

## 目录结构

```text
base/          基础类型与事件
theme/         主题
render/        绘制
layout/        布局
window/        窗口
controls/      控件
ext/           扩展控件
include/       对外头文件
tests/         测试
```

## 许可证

Apache License 2.0，详见 [LICENSE](LICENSE)。