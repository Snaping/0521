import { create } from "zustand";

export type ViewMode = "full" | "section" | "underground" | "closeup";

export type LayerKey = "arches" | "seats" | "hypogeum" | "arena" | "columns";

export interface PartInfo {
  id: string;
  title: string;
  latin?: string;
  summary: string;
  details: string[];
}

interface SceneState {
  viewMode: ViewMode;
  autoRotate: boolean;
  layers: Record<LayerKey, boolean>;
  selectedPart: string | null;
  setViewMode: (m: ViewMode) => void;
  setAutoRotate: (v: boolean) => void;
  toggleLayer: (k: LayerKey) => void;
  setSelectedPart: (id: string | null) => void;
}

export const useSceneStore = create<SceneState>((set) => ({
  viewMode: "full",
  autoRotate: true,
  layers: {
    arches: true,
    seats: true,
    hypogeum: true,
    arena: true,
    columns: true,
  },
  selectedPart: null,
  setViewMode: (m) => set({ viewMode: m }),
  setAutoRotate: (v) => set({ autoRotate: v }),
  toggleLayer: (k) =>
    set((s) => ({ layers: { ...s.layers, [k]: !s.layers[k] } })),
  setSelectedPart: (id) => set({ selectedPart: id }),
}));

export const PART_INFO: Record<string, PartInfo> = {
  arches: {
    id: "arches",
    title: "三层拱券",
    latin: "Arcus Triplicis Ordinis",
    summary:
      "斗兽场外墙由 80 个拱券连续环绕三层，每层采用不同柱式，共 240 根柱子，是古罗马建筑工程的巅峰。",
    details: [
      "第一层：多立克柱式 (Doric)，朴素有力，支撑整体结构",
      "第二层：爱奥尼柱式 (Ionic)，优雅卷涡，过渡中层",
      "第三层：科林斯柱式 (Corinthian)，华丽茛苕叶，顶层装饰",
      "每个拱券宽约 6.35 米，高约 8.2 米",
      "拱券之间的通道（Vomitoria）可让 5 万名观众在数分钟内入场离场",
    ],
  },
  seats: {
    id: "seats",
    title: "座位等级",
    latin: "Maeniana",
    summary:
      "座位严格按社会阶层排列，共约 5 万个座位，反映古罗马社会等级制度。",
    details: [
      "Ima Cavea (元老院席)：最底层，供元老院议员、执政官等贵族",
      "Media Cavea (骑士席)：中层，供骑士阶级 (Equites)",
      "Summa Cavea (平民席)：上层，供普通公民 (Plebs)",
      "Summum Maenianum (妇孺席)：最顶层与柱廊，供妇女与贫民",
      "Pulvinar (皇家包厢)：皇帝与皇室成员的专属观礼台",
    ],
  },
  hypogeum: {
    id: "hypogeum",
    title: "地下系统",
    latin: "Hypogeum",
    summary:
      "地下两层走廊与 32 部升降机关，是斗兽场的技术心脏，用于藏匿野兽、角斗士与舞台道具。",
    details: [
      "由图密善皇帝 (Domitian) 于公元 90 年代加建",
      "2 层共 80 个地下房间，支撑中央活动地板",
      "32 部人力驱动的升降机关 (Elevator)，可将野兽快速运至舞台",
      "中央主轴与 15 条横向通道形成网格",
      "通过复杂的滑轮系统 (Pegma) 实现大型布景的升降",
    ],
  },
  arena: {
    id: "arena",
    title: "舞台场地",
    latin: "Arena",
    summary:
      "中央椭圆形沙土地面，长 87 米、宽 55 米，上演角斗士与野兽的殊死搏斗。",
    details: [
      "铺以厚厚的沙土吸收血迹",
      "可注水模拟海战 (Naumachia)",
      "四周 4 米高的围墙 (Podium) 保护观众",
      "12 面角斗士专用出口 (Portae)",
    ],
  },
  columns: {
    id: "columns",
    title: "柱式外墙",
    summary:
      "外墙使用石灰石凝灰岩建造，原高 48 米，现南翼仍保存较完整。",
    details: [
      "材料：Travertine 石灰华，通过铁钳连接",
      "外墙高度：原 48 米，现存约 42 米",
      "周长：527 米 (1,729 英尺)",
      "80 根柱子分三层，每层对应不同柱式",
      "地震 (1349) 与采石破坏导致北翼倒塌",
    ],
  },
};
