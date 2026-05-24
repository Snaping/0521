# 技术架构文档：正弦波叠加动画

## 1. 架构设计

```mermaid
flowchart LR
    U["浏览器"] --> F["React 18 前端"]
    F --> C["Canvas 渲染层"]
    F --> S["Zustand 状态"]
    S --> P["波形计算工具"]
    F --> UI["Tailwind UI 组件"]
    style U fill:#0b1724,color:#fff
    style F fill:#1e3a8a,color:#fff
    style C fill:#00e5ff,color:#000
    style S fill:#f59e0b,color:#000
    style P fill:#10b981,color:#fff
    style UI fill:#64748b,color:#fff
```

## 2. 技术说明
- 前端：React 18 + TypeScript + Vite
- 样式：TailwindCSS 3
- 状态：Zustand
- 图标：lucide-react
- 后端：无（纯前端）
- 初始化工具：vite-init，模板 `react-ts`

## 3. 路由定义
| 路由 | 用途 |
|-----|------|
| `/` | 主页面（画布 + 控制面板） |

## 4. 目录结构
```
src/
├── components/
│   ├── SeismicCanvas.tsx      # 主画布（Canvas 渲染）
│   ├── WaveControls.tsx       # 分波参数控制（可加/删）
│   ├── ToolBar.tsx            # 播放/暂停/速度/预设
│   ├── EquationBadge.tsx      # 数学表达式显示
│   └── Epicenter.tsx          # 震源脉冲装饰
├── pages/
│   └── Home.tsx
├── stores/
│   └── waveStore.ts           # Zustand 状态
├── utils/
│   └── waveform.ts            # 波形计算与预设
├── App.tsx
├── main.tsx
└── index.css
```

## 5. 数据模型
```ts
interface Wave {
  id: string;
  amplitude: number; // 0.1 ~ 3
  frequency: number; // 0.1 ~ 5 Hz
  phase: number;     // 0 ~ 2π
  color: string;     // 分波颜色
  visible: boolean;
}

interface WaveState {
  waves: Wave[];
  time: number;
  speed: number;     // 时间推进倍率
  playing: boolean;
  showGrid: boolean;
  showComponents: boolean;
  preset: string;
}
```

## 6. 核心算法
1. **叠加公式**：`y(t, x) = Σ A_i · sin(2π f_i (t - x/v) + φ_i)`，其中 v 为波速（固定），绘制时 x 对应画布横坐标
2. **时间推进**：requestAnimationFrame 循环，每帧 `time += delta * speed`
3. **高性能渲染**：每帧 `clearRect` → 网格 → 分波 → 叠加波；缓存宽度采样，避免每帧重复计算
