# 考古地层文物展示平台 技术架构

## 1. 架构设计
```mermaid
flowchart LR
    "浏览器" --> "React 前端 (Vite)"
    "React 前端" --> "数据层 (本地 JSON)"
    "数据层" --> "文物数据 / 地层数据"
```

本项目为纯前端展示，无需后端。所有文物与地层数据以 TypeScript 数据文件形式内置。

## 2. 技术选型
- 前端框架：React 18 + TypeScript
- 构建工具：Vite 5
- 样式方案：Tailwind CSS 3
- 状态管理：Zustand（极简全局状态：当前地层索引、自动播放开关、已展开层集合）
- 动画：纯 CSS + framer-motion 用于挖掘过程、文物浮现、弹窗过渡
- 图标：lucide-react
- 路由：react-router-dom（首页与挖掘页）

## 3. 路由定义

| 路由 | 用途 |
|------|------|
| `/` | 首页 / 引导页 |
| `/excavate` | 核心挖掘页 |

## 4. 数据模型

### 4.1 数据结构

```ts
interface Artifact {
  id: string;
  name: string;
  dynasty: string;        // 所属朝代/时代
  period: string;         // 大致年代区间，如 "约公元前 1200 年"
  material: string;       // 材质
  location: string;       // 出土地点
  description: string;    // 简介
  image?: string;         // 可选图片（可用占位或内置 SVG 风格插画）
  color?: string;         // 文物配色
}

interface StratLayer {
  id: string;
  name: string;           // 地层名称
  depth: [number, number];// 深度区间（米）
  era: string;            // 对应年代
  eraColor: string;       // 地层颜色
  description: string;    // 地层说明
  artifacts: Artifact[];
}
```

### 4.2 地层列表（由浅到深）
1. 表土层（现代/近现代，0–0.5m）
2. 文化层 1（明清，0.5–1.5m）
3. 文化层 2（唐宋，1.5–3m）
4. 文化层 3（秦汉，3–5m）
5. 文化层 4（商周，5–7m）
6. 文化层 5（新石器时代，7–9m）
7. 生土层（旧石器时代，9–11m+）

每层配置 3–5 件典型文物，形成一套从浅到深、由近及远的"时间倒流"叙事。
