import { useTriangle } from "@/hooks/useTriangle";

const VIEW = 560;

export default function TriangleCanvas() {
  const { a, b, c } = useTriangle();
  const scale = 180 / Math.max(a, b, 10);
  const ax = a * scale;
  const by = b * scale;

  const R = { x: 200, y: 400 };
  const A = { x: R.x + ax, y: R.y };
  const B = { x: R.x, y: R.y - by };

  const squareA: Pt[] = [
    [R.x, R.y],
    [A.x, A.y],
    [A.x, A.y + ax],
    [R.x, R.y + ax],
  ];
  const squareB: Pt[] = [
    [R.x, R.y],
    [R.x - by, R.y],
    [B.x - by, B.y],
    [B.x, B.y],
  ];
  const squareC: Pt[] = [
    [A.x, A.y],
    [B.x, B.y],
    [B.x + by, B.y - ax],
    [A.x + by, A.y - ax],
  ];

  const midA = midpoint(squareA[0], squareA[1], squareA[2], squareA[3]);
  const midB = midpoint(squareB[0], squareB[1], squareB[2], squareB[3]);
  const midC = midpoint(squareC[0], squareC[1], squareC[2], squareC[3]);

  return (
    <div className="relative overflow-hidden rounded-2xl border border-white/10 bg-gradient-to-br from-[#0f0c29] via-[#1a1440] to-[#0f0c29] backdrop-blur-sm">
      <div className="pointer-events-none absolute inset-0 opacity-[0.15]"
        style={{
          backgroundImage:
            "linear-gradient(rgba(251,191,36,0.25) 1px, transparent 1px), linear-gradient(90deg, rgba(251,191,36,0.25) 1px, transparent 1px)",
          backgroundSize: "40px 40px",
        }}
      />
      <div className="pointer-events-none absolute -left-20 top-20 h-60 w-60 rounded-full bg-amber-400/10 blur-3xl" />
      <div className="pointer-events-none absolute -right-16 -bottom-20 h-60 w-60 rounded-full bg-teal-400/10 blur-3xl" />

      <svg
        viewBox={`0 0 ${VIEW} ${VIEW}`}
        className="relative block h-auto w-full"
        preserveAspectRatio="xMidYMid meet"
      >
        <defs>
          <filter id="glow-amber" x="-50%" y="-50%" width="200%" height="200%">
            <feGaussianBlur stdDeviation="4" result="b" />
            <feMerge>
              <feMergeNode in="b" />
              <feMergeNode in="SourceGraphic" />
            </feMerge>
          </filter>
          <filter id="glow-teal" x="-50%" y="-50%" width="200%" height="200%">
            <feGaussianBlur stdDeviation="4" result="b" />
            <feMerge>
              <feMergeNode in="b" />
              <feMergeNode in="SourceGraphic" />
            </feMerge>
          </filter>
          <filter id="glow-fuchsia" x="-50%" y="-50%" width="200%" height="200%">
            <feGaussianBlur stdDeviation="5" result="b" />
            <feMerge>
              <feMergeNode in="b" />
              <feMergeNode in="SourceGraphic" />
            </feMerge>
          </filter>
        </defs>

        <polygon
          points={squareA.map((p) => p.join(",")).join(" ")}
          fill="rgba(251,191,36,0.18)"
          stroke="#fbbf24"
          strokeWidth={1.5}
          strokeDasharray="4 3"
          filter="url(#glow-amber)"
        />
        <polygon
          points={squareB.map((p) => p.join(",")).join(" ")}
          fill="rgba(45,212,191,0.18)"
          stroke="#2dd4bf"
          strokeWidth={1.5}
          strokeDasharray="4 3"
          filter="url(#glow-teal)"
        />
        <polygon
          points={squareC.map((p) => p.join(",")).join(" ")}
          fill="rgba(240,171,252,0.18)"
          stroke="#f0abfc"
          strokeWidth={1.5}
          strokeDasharray="4 3"
          filter="url(#glow-fuchsia)"
        />

        <polygon
          points={`${R.x},${R.y} ${A.x},${A.y} ${B.x},${B.y}`}
          fill="rgba(255,255,255,0.06)"
          stroke="#ffffff"
          strokeWidth={2.5}
          strokeLinejoin="round"
          filter="url(#glow-amber)"
        />

        <rect
          x={R.x}
          y={R.y - 12}
          width={12}
          height={12}
          fill="none"
          stroke="#fbbf24"
          strokeWidth={1.5}
        />

        <text
          x={midA.x}
          y={midA.y}
          textAnchor="middle"
          dominantBaseline="middle"
          className="fill-amber-300 font-display italic"
          style={{ fontSize: 22 }}
        >
          a²
        </text>
        <text
          x={midA.x}
          y={midA.y + 22}
          textAnchor="middle"
          dominantBaseline="middle"
          className="fill-amber-200/70 font-mono"
          style={{ fontSize: 12 }}
        >
          {(a * a).toFixed(2)}
        </text>

        <text
          x={midB.x}
          y={midB.y}
          textAnchor="middle"
          dominantBaseline="middle"
          className="fill-teal-300 font-display italic"
          style={{ fontSize: 22 }}
        >
          b²
        </text>
        <text
          x={midB.x}
          y={midB.y + 22}
          textAnchor="middle"
          dominantBaseline="middle"
          className="fill-teal-200/70 font-mono"
          style={{ fontSize: 12 }}
        >
          {(b * b).toFixed(2)}
        </text>

        <text
          x={midC.x}
          y={midC.y}
          textAnchor="middle"
          dominantBaseline="middle"
          className="fill-fuchsia-300 font-display italic"
          style={{ fontSize: 24 }}
        >
          c²
        </text>
        <text
          x={midC.x}
          y={midC.y + 24}
          textAnchor="middle"
          dominantBaseline="middle"
          className="fill-fuchsia-200/70 font-mono"
          style={{ fontSize: 12 }}
        >
          {(c * c).toFixed(2)}
        </text>

        <text
          x={(R.x + A.x) / 2}
          y={R.y + 24}
          textAnchor="middle"
          className="fill-amber-300 font-mono"
          style={{ fontSize: 14 }}
        >
          a = {a.toFixed(1)}
        </text>
        <text
          x={R.x - 18}
          y={(R.y + B.y) / 2}
          textAnchor="end"
          dominantBaseline="middle"
          className="fill-teal-300 font-mono"
          style={{ fontSize: 14 }}
        >
          b = {b.toFixed(1)}
        </text>
        <text
          x={(A.x + B.x) / 2 + 14}
          y={(A.y + B.y) / 2 - 10}
          textAnchor="middle"
          className="fill-fuchsia-300 font-mono"
          style={{ fontSize: 14 }}
        >
          c = {c.toFixed(2)}
        </text>

        {[R, A, B].map((p, i) => (
          <circle
            key={i}
            cx={p.x}
            cy={p.y}
            r={4}
            fill="#fff"
            filter="url(#glow-amber)"
          />
        ))}
      </svg>

      <div className="pointer-events-none absolute bottom-3 left-4 text-[10px] uppercase tracking-[0.25em] text-white/30">
        a² + b² = c²
      </div>
    </div>
  );
}

type Pt = [number, number];

function midpoint(...pts: Pt[]): { x: number; y: number } {
  const sx = pts.reduce((s, p) => s + p[0], 0);
  const sy = pts.reduce((s, p) => s + p[1], 0);
  return { x: sx / pts.length, y: sy / pts.length };
}
