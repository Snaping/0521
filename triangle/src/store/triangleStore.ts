import { create } from "zustand";

interface TriangleState {
  a: number;
  b: number;
  setA: (v: number) => void;
  setB: (v: number) => void;
  reset: () => void;
}

const INITIAL_A = 3;
const INITIAL_B = 4;

export const useTriangleStore = create<TriangleState>((set) => ({
  a: INITIAL_A,
  b: INITIAL_B,
  setA: (v) => set({ a: clamp(v, 1, 10) }),
  setB: (v) => set({ b: clamp(v, 1, 10) }),
  reset: () => set({ a: INITIAL_A, b: INITIAL_B }),
}));

function clamp(v: number, min: number, max: number): number {
  return Math.max(min, Math.min(max, v));
}
