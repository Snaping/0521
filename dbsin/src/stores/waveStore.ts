import { create } from "zustand";
import type { Wave } from "../utils/waveform";
import { PALETTE, createWave, presetWaves } from "../utils/waveform";

interface WaveState {
  waves: Wave[];
  time: number;
  speed: number;
  playing: boolean;
  showGrid: boolean;
  showComponents: boolean;
  preset: string;

  setTime: (t: number) => void;
  tick: (dt: number) => void;
  setPlaying: (v: boolean) => void;
  togglePlay: () => void;
  setSpeed: (v: number) => void;
  reset: () => void;
  setShowGrid: (v: boolean) => void;
  setShowComponents: (v: boolean) => void;
  loadPreset: (id: string) => void;
  addWave: () => void;
  removeWave: (id: string) => void;
  updateWave: (id: string, patch: Partial<Wave>) => void;
}

const initialPreset = "default";
const initialWaves = presetWaves(initialPreset);

export const useWaveStore = create<WaveState>((set, get) => ({
  waves: initialWaves,
  time: 0,
  speed: 1,
  playing: true,
  showGrid: true,
  showComponents: true,
  preset: initialPreset,

  setTime: (t) => set({ time: t }),
  tick: (dt) => set({ time: get().time + dt * get().speed }),
  setPlaying: (v) => set({ playing: v }),
  togglePlay: () => set((s) => ({ playing: !s.playing })),
  setSpeed: (v) => set({ speed: v }),
  reset: () => set({ time: 0 }),
  setShowGrid: (v) => set({ showGrid: v }),
  setShowComponents: (v) => set({ showComponents: v }),

  loadPreset: (id) => set({ preset: id, waves: presetWaves(id), time: 0 }),

  addWave: () => {
    const waves = get().waves;
    const color = PALETTE[waves.length % PALETTE.length];
    const amp = Math.max(0.2, 1 / (waves.length + 1));
    const freq = 0.5 + Math.random() * 3;
    const phase = Math.random() * Math.PI * 2;
    set({ waves: [...waves, createWave(amp, freq, phase, color)] });
  },

  removeWave: (id) => {
    const waves = get().waves;
    if (waves.length <= 1) return;
    set({ waves: waves.filter((w) => w.id !== id) });
  },

  updateWave: (id, patch) =>
    set({
      waves: get().waves.map((w) => (w.id === id ? { ...w, ...patch } : w)),
    }),
}));
