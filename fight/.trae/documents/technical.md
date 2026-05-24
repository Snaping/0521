# 技术架构文档：罗马斗兽场 3D 展示

## 1. 架构设计
```mermaid
flowchart LR
  "Browser" --> "React 18 + Vite"
  "React 18 + Vite" --> "Three.js / R3F / Drei"
  "Three.js / R3F / Drei" --> "3D 场景层"
  "3D 场景层" --> "拱券模块"
  "3D 场景层" --> "座位分层模块"
  "3D 场景层" --> "地下系统模块"
```

## 2. 技术说明
- 前端：React 18 + TypeScript + Vite + Tailwind CSS
- 3D 渲染：three、@react-three/fiber、@react-three/drei、@react-three/postprocessing
- 状态管理：zustand
- 图标：lucide-react
- 后端：无（纯前端）

## 3. 路由定义
| 路由 | 用途 |
|------|------|
| `/` | 主展示页（单页应用） |

## 4. 核心组件
- `ColosseumScene`：3D 场景容器，含相机、灯光、后处理
- `ColosseumModel`：斗兽场整体模型，组合拱券、座位、地下子模块
- `ArchesLayer`：三层拱券系统（Doric / Ionic / Corinthian）
- `SeatingTier`：座位等级分层（Senator/Equite/Plebs/Matricidae）
- `Hypogeum`：地下走廊、升降机关、通道网络
- `ControlPanel`：视角切换、图层显隐按钮
- `InfoPanel`：构件信息展示面板
- `LegendBar`：颜色图例栏

## 5. 状态模型
使用 zustand 管理：当前视角模式、各图层可见性、选中构件 ID、自动旋转开关。
