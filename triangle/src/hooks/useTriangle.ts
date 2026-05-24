import { useTriangleStore } from "@/store/triangleStore";

export function useTriangle() {
  const a = useTriangleStore((s) => s.a);
  const b = useTriangleStore((s) => s.b);
  const setA = useTriangleStore((s) => s.setA);
  const setB = useTriangleStore((s) => s.setB);
  const reset = useTriangleStore((s) => s.reset);

  const c = Math.sqrt(a * a + b * b);
  const aSq = a * a;
  const bSq = b * b;
  const cSq = c * c;
  const sumAB = aSq + bSq;

  return {
    a,
    b,
    c,
    aSq,
    bSq,
    cSq,
    sumAB,
    setA,
    setB,
    reset,
  };
}
