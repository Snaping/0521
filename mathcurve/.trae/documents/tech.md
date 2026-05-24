# 二次函数曲线探索器 技术架构

## 1. 架构设计

```mermaid
flowchart LR
    UI["React 组件层"] --> State["Zustand 状态层"]
    State --> Math["数学工具模块"]
    Math --> Canvas["Canvas 渲染层"]
    State --> Canvas
```

前端单页应用,无后端。数学计算与状态管理在浏览器内完成,Canvas 2D 负责绘制。

## 2. 技术描述
- 前端:React 18 + TypeScript + Vite + Tailwind CSS + Zustand
- 图标:lucide-react
- 初始化模板:react-ts(纯前端,无需后端)
- 后端:无
- 数据库:无

## 3. 路由定义
| 路由 | 用途 |
| --- | --- |
| `/` | 主页面(曲线探索器) |

## 4. 目录结构
```
src/
├── App.tsx                    # 应用入口,组合各模块
├── main.tsx                   # 挂载点
├── index.css                  # 全局样式 + Tailwind
├── components/
│   ├── Header.tsx             # 顶部标题栏
│   ├── ControlPanel.tsx       # a/b/c 参数滑杆与预设
│   ├── AnimationControls.tsx  # 动画播放/暂停/速度/目标参数
│   ├── CurveCanvas.tsx        # Canvas 画布组件
│   ├── InfoPanel.tsx          # 信息面板(函数式、顶点、焦点等)
│   └── ViewControls.tsx       # 缩放/重置视图
├── hooks/
│   ├── useQuadraticAnimation.ts  # 动画循环 hook
│   └── useCanvasInteraction.ts   # 画布缩放/平移 hook
├── store/
│   └── useQuadraticStore.ts      # Zustand 状态(a/b/c、视图、动画)
└── utils/
    └── math.ts                   # 二次函数数学计算工具
```

## 5. 数据模型(Zustand Store 定义)

```ts
interface QuadraticState {
  a: number;
  b: number;
  c: number;
  view: { offsetX: number; offsetY: number; scale: number };
  animation: {
    playing: boolean;
    target: 'a' | 'b' | 'c';
    speed: number;       // 每秒变化量
    range: [number, number];
    direction: 1 | -1;
  };
  // actions
  setA: (v: number) => void;
  setB: (v: number) => void;
  setC: (v: number) => void;
  setParams: (a: number, b: number, c: number) => void;
  reset: () => void;
  setView: (partial: Partial<QuadraticState['view']>) => void;
  resetView: () => void;
  playAnim: () => void;
  pauseAnim: () => void;
  setAnimTarget: (t: 'a' | 'b' | 'c') => void;
  setAnimSpeed: (s: number) => void;
}
```

## 6. 数学工具函数接口

```ts
// 计算 y = ax² + bx + c
export function evalQuad(a: number, b: number, c: number, x: number): number;

// 顶点坐标 (-b/(2a), c - b²/(4a))
export function vertex(a: number, b: number, c: number): { x: number; y: number };

// 焦点坐标: 顶点 y + 1/(4a)
export function focus(a: number, b: number, c: number): { x: number; y: number };

// 准线方程 y = k
export function directrix(a: number, b: number, c: number): number;

// 判别式 Δ = b² - 4ac
export function discriminant(a: number, b: number, c: number): number;

// 求根
export function roots(a: number, b: number, c: number): number[];

// 生成曲线采样点
export function sampleCurve(
  a: number, b: number, c: number,
  xMin: number, xMax: number, steps: number
): Array<{ x: number; y: number }>;
```

## 7. 关键技术决策
- **Canvas 2D** 而非 SVG:曲线采样点多,Canvas 性能更优,便于后续扩展动画轨迹。
- **Zustand**: 轻量、简洁、支持 selector,适合本项目小体量状态管理。
- **动画实现**:requestAnimationFrame 驱动,根据 elapsed time × speed 计算参数增量,双向循环(到边界反弹)。
- **坐标变换**:画布内部维护 `worldToScreen` / `screenToWorld` 变换函数,统一处理缩放与平移。
- **自适应采样**:根据视图缩放与画布宽度动态调整采样点数,保证平滑与性能平衡。
