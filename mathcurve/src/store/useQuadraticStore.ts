import { create } from "zustand";

export type AnimTarget = "a" | "b" | "c";

interface ViewState {
  offsetX: number;
  offsetY: number;
  scale: number;
}

interface AnimState {
  playing: boolean;
  target: AnimTarget;
  speed: number;
  range: [number, number];
  direction: 1 | -1;
}

interface QuadraticState {
  a: number;
  b: number;
  c: number;
  view: ViewState;
  animation: AnimState;
  setA: (v: number) => void;
  setB: (v: number) => void;
  setC: (v: number) => void;
  setParams: (a: number, b: number, c: number) => void;
  reset: () => void;
  setView: (partial: Partial<ViewState>) => void;
  resetView: () => void;
  playAnim: () => void;
  pauseAnim: () => void;
  toggleAnim: () => void;
  setAnimTarget: (t: AnimTarget) => void;
  setAnimSpeed: (s: number) => void;
  stepAnim: (deltaSec: number) => void;
}

const DEFAULT_VIEW: ViewState = { offsetX: 0, offsetY: 0, scale: 48 };
const DEFAULT_ANIM: AnimState = {
  playing: false,
  target: "a",
  speed: 1.2,
  range: [-5, 5],
  direction: 1,
};
const PARAM_RANGE: Record<AnimTarget, [number, number]> = {
  a: [-10, 10],
  b: [-10, 10],
  c: [-10, 10],
};

function clampParam(v: number, t: AnimTarget): number {
  const [lo, hi] = PARAM_RANGE[t];
  return Math.max(lo, Math.min(hi, v));
}

export const useQuadraticStore = create<QuadraticState>((set, get) => ({
  a: 1,
  b: 0,
  c: 0,
  view: { ...DEFAULT_VIEW },
  animation: { ...DEFAULT_ANIM },

  setA: (v) => set({ a: clampParam(v, "a") }),
  setB: (v) => set({ b: clampParam(v, "b") }),
  setC: (v) => set({ c: clampParam(v, "c") }),
  setParams: (a, b, c) =>
    set({
      a: clampParam(a, "a"),
      b: clampParam(b, "b"),
      c: clampParam(c, "c"),
    }),
  reset: () => set({ a: 1, b: 0, c: 0 }),

  setView: (partial) =>
    set((s) => ({ view: { ...s.view, ...partial } })),
  resetView: () => set({ view: { ...DEFAULT_VIEW } }),

  playAnim: () => set((s) => ({ animation: { ...s.animation, playing: true } })),
  pauseAnim: () => set((s) => ({ animation: { ...s.animation, playing: false } })),
  toggleAnim: () =>
    set((s) => ({ animation: { ...s.animation, playing: !s.animation.playing } })),
  setAnimTarget: (t) =>
    set((s) => ({
      animation: {
        ...s.animation,
        target: t,
        range: t === "a" ? [-5, 5] : [-10, 10],
      },
    })),
  setAnimSpeed: (speed) =>
    set((s) => ({ animation: { ...s.animation, speed } })),

  stepAnim: (deltaSec) => {
    const { animation, a, b, c } = get();
    if (!animation.playing) return;
    const { target, speed, range: [lo, hi], direction } = animation;
    const curVal = target === "a" ? a : target === "b" ? b : c;
    let next = curVal + direction * speed * deltaSec;
    let nextDir = direction;
    if (next > hi) {
      next = hi;
      nextDir = -1;
    } else if (next < lo) {
      next = lo;
      nextDir = 1;
    }
    const patch: Partial<QuadraticState> = {};
    if (target === "a") patch.a = next;
    if (target === "b") patch.b = next;
    if (target === "c") patch.c = next;
    if (nextDir !== direction) {
      set({
        ...patch,
        animation: { ...get().animation, direction: nextDir },
      });
    } else {
      set(patch as QuadraticState);
    }
  },
}));

export const PARAM_RANGES = PARAM_RANGE;
