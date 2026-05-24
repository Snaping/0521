export interface Wave {
  id: string;
  amplitude: number;
  frequency: number;
  phase: number;
  color: string;
  visible: boolean;
}

export interface WavePreset {
  id: string;
  name: string;
  description: string;
  waves: Omit<Wave, "id" | "visible">[];
}

export const PALETTE = [
  "#00e5ff",
  "#ff4d4f",
  "#ffb547",
  "#10e0a0",
  "#c084fc",
  "#f472b6",
  "#38bdf8",
  "#facc15",
];

export const PRESETS: WavePreset[] = [
  {
    id: "default",
    name: "默认三波",
    description: "三条标准正弦波的基础叠加",
    waves: [
      { amplitude: 1.0, frequency: 1.0, phase: 0, color: PALETTE[0] },
      { amplitude: 0.6, frequency: 2.5, phase: 0.5, color: PALETTE[1] },
      { amplitude: 0.35, frequency: 4.2, phase: 1.2, color: PALETTE[2] },
    ],
  },
  {
    id: "p-wave",
    name: "P 波（纵波）",
    description: "高频小振幅，模拟地震初至压缩波",
    waves: [
      { amplitude: 0.45, frequency: 3.2, phase: 0, color: PALETTE[0] },
      { amplitude: 0.3, frequency: 4.8, phase: 0.8, color: PALETTE[1] },
      { amplitude: 0.18, frequency: 6.1, phase: 1.4, color: PALETTE[2] },
    ],
  },
  {
    id: "s-wave",
    name: "S 波（横波）",
    description: "中频较强振幅，模拟剪切波",
    waves: [
      { amplitude: 0.9, frequency: 1.6, phase: 0, color: PALETTE[3] },
      { amplitude: 0.55, frequency: 2.3, phase: 1.0, color: PALETTE[4] },
      { amplitude: 0.3, frequency: 3.1, phase: 2.1, color: PALETTE[5] },
    ],
  },
  {
    id: "rayleigh",
    name: "瑞雷面波",
    description: "低频大振幅，模拟地表面波",
    waves: [
      { amplitude: 1.4, frequency: 0.6, phase: 0, color: PALETTE[6] },
      { amplitude: 0.9, frequency: 0.9, phase: 0.7, color: PALETTE[7] },
      { amplitude: 0.5, frequency: 1.3, phase: 1.5, color: PALETTE[1] },
    ],
  },
  {
    id: "decay",
    name: "衰减震波",
    description: "加入衰减因子的复合波形（通过叠加表现）",
    waves: [
      { amplitude: 1.2, frequency: 0.8, phase: 0, color: PALETTE[0] },
      { amplitude: 0.7, frequency: 1.8, phase: 0.3, color: PALETTE[2] },
      { amplitude: 0.4, frequency: 2.9, phase: 1.0, color: PALETTE[5] },
      { amplitude: 0.25, frequency: 4.5, phase: 2.0, color: PALETTE[3] },
    ],
  },
  {
    id: "chaos",
    name: "地震乱波",
    description: "多频强振幅叠加，模拟剧烈震动",
    waves: [
      { amplitude: 1.5, frequency: 0.7, phase: 0, color: PALETTE[1] },
      { amplitude: 1.1, frequency: 1.4, phase: 0.9, color: PALETTE[2] },
      { amplitude: 0.8, frequency: 2.6, phase: 1.6, color: PALETTE[0] },
      { amplitude: 0.55, frequency: 3.8, phase: 2.3, color: PALETTE[4] },
      { amplitude: 0.4, frequency: 5.2, phase: 0.4, color: PALETTE[5] },
    ],
  },
];

export function createWave(
  amplitude = 1,
  frequency = 1,
  phase = 0,
  color = PALETTE[0]
): Wave {
  return {
    id:
      typeof crypto !== "undefined" && "randomUUID" in crypto
        ? crypto.randomUUID()
        : `${Date.now()}-${Math.random().toString(36).slice(2, 8)}`,
    amplitude,
    frequency,
    phase,
    color,
    visible: true,
  };
}

export function presetWaves(presetId: string): Wave[] {
  const preset = PRESETS.find((p) => p.id === presetId) ?? PRESETS[0];
  return preset.waves.map((w) => createWave(w.amplitude, w.frequency, w.phase, w.color));
}
