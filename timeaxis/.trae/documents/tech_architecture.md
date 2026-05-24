## 1. 架构设计
纯前端应用，无后端。

```mermaid
flowchart TD
  A["前端 React + Vite"] --> B["组件层"]
  B --> C["状态层 Zustand"]
  C --> D["数据层 (本地 JSON/TS)"]
```

## 2. 技术说明
- 前端：React 18 + TypeScript + Vite + Tailwind CSS 3 + Zustand
- 初始化工具：vite-init（使用 react-ts 模板
- 后端：无
- 数据：本地 TypeScript 数据文件

## 3. 路由定义
| 路由 | 用途 |
|-------|---------|
| / | 首页（时间轴主界面） |

## 4. 数据模型
### 4.1 数据结构
```
Event {
  id: string
  year: number
  era: 'ancient' | 'medieval' | 'earlyModern' | 'modern' | 'contemporary'
  title: string
  summary: string
  location: string
  figures: string[]
  impact: string
  readMore: string
  icon: string
}
```
