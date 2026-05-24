export function evalQuad(a: number, b: number, c: number, x: number): number {
  return a * x * x + b * x + c;
}

export function vertex(a: number, b: number, c: number): { x: number; y: number } {
  if (Math.abs(a) < 1e-9) {
    return { x: NaN, y: NaN };
  }
  const x = -b / (2 * a);
  const y = c - (b * b) / (4 * a);
  return { x, y };
}

export function focus(a: number, b: number, c: number): { x: number; y: number } {
  if (Math.abs(a) < 1e-9) return { x: NaN, y: NaN };
  const v = vertex(a, b, c);
  return { x: v.x, y: v.y + 1 / (4 * a) };
}

export function directrix(a: number, b: number, c: number): number {
  if (Math.abs(a) < 1e-9) return NaN;
  const v = vertex(a, b, c);
  return v.y - 1 / (4 * a);
}

export function discriminant(a: number, b: number, c: number): number {
  return b * b - 4 * a * c;
}

export function roots(a: number, b: number, c: number): number[] {
  if (Math.abs(a) < 1e-9) {
    if (Math.abs(b) < 1e-9) return [];
    return [-c / b];
  }
  const d = discriminant(a, b, c);
  if (d < 0) return [];
  if (Math.abs(d) < 1e-9) return [-b / (2 * a)];
  const sq = Math.sqrt(d);
  return [(-b - sq) / (2 * a), (-b + sq) / (2 * a)].sort((p, q) => p - q);
}

export function sampleCurve(
  a: number,
  b: number,
  c: number,
  xMin: number,
  xMax: number,
  steps: number,
): Array<{ x: number; y: number }> {
  const pts: Array<{ x: number; y: number }> = [];
  const dx = (xMax - xMin) / steps;
  for (let i = 0; i <= steps; i++) {
    const x = xMin + i * dx;
    pts.push({ x, y: evalQuad(a, b, c, x) });
  }
  return pts;
}

export function formatNum(v: number, digits = 2): string {
  if (!isFinite(v)) return "—";
  const r = Number(v.toFixed(digits));
  return Object.is(r, -0) ? "0" : String(r);
}

export function buildEquation(a: number, b: number, c: number): string {
  const aStr =
    Math.abs(a - 1) < 1e-9
      ? ""
      : Math.abs(a + 1) < 1e-9
        ? "-"
        : formatNum(a);
  const bAbs = Math.abs(b);
  const bStr =
    Math.abs(b) < 1e-9
      ? ""
      : (b > 0 ? " + " : " − ") +
        (Math.abs(bAbs - 1) < 1e-9 ? "" : formatNum(bAbs)) +
        "x";
  const cStr = Math.abs(c) < 1e-9 ? "" : (c > 0 ? " + " : " − ") + formatNum(Math.abs(c));
  return `y = ${aStr}x²${bStr}${cStr}`;
}
