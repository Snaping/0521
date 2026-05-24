# 勾股定理可视化 — 技术架构文档

## 1. 架构设计

```mermaid
flowchart LR
    A["浏览器"] --> B["React 18 + Vite"]
    B --> C["SVG 几何渲染"]
    B --> D["状态管理 zustand"]
    D --> C
```

纯前端单页应用，无后端、无数据库。

## 2. 技术描述

- 前端框架：React 18 + TypeScript
- 构建工具：Vite
- 样式方案：Tailwind CSS 3 + 自定义 CSS 变量
- 状态管理：zustand
- 图标库：lucide-react
- 几何渲染：原生 SVG（性能足够、交互简单）
- 后端：无
- 数据库：无

## 3. 路由定义

| 路由 | 用途 |
| ---- | ---- |
| `/` | 主页面：包含 SVG 画布、滑块、公式、面积对比 |

## 4. 数据模型

无持久化数据。运行时使用 zustand 存储：

```ts
interface TriangleState {
  a: number;        // 直角边 a，范围 [1, 10]
  b: number;        // 直角边 b，范围 [1, 10]
  setA: (v: number) => void;
  setB: (v: number) => void;
  reset: () => void;
}
```

## 5. 项目结构

```
src/
├── components/
│   ├── TriangleCanvas.tsx   # SVG 三角形 + 三个正方形绘制
│   ├── SideSlider.tsx       # 单个滑块控制
│   ├── FormulaPanel.tsx     # a² + b² = c² 公式展示
│   └── AreaCompare.tsx      # 面积对比色块
├── hooks/
│   └── useTriangle.ts       # 可复用的几何计算 hook
├── store/
│   └── triangleStore.ts     # zustand 状态
├── pages/
│   └── Home.tsx             # 主页面（合成所有模块）
├── App.tsx
├── main.tsx
└── index.css
```
