import { useTriangle } from "@/hooks/useTriangle";

export default function AreaCompare() {
  const { aSq, bSq, cSq } = useTriangle();
  const max = Math.max(aSq, bSq, cSq);

  return (
    <div className="rounded-2xl border border-white/10 bg-white/[0.03] p-5 backdrop-blur-sm">
      <div className="mb-4 flex items-center justify-between">
        <div className="text-xs uppercase tracking-[0.25em] text-white/40">
          面积对比
        </div>
        <div className="text-[10px] uppercase tracking-widest text-white/30">
          a² + b² = c²
        </div>
      </div>

      <div className="grid grid-cols-3 gap-3">
        <Bar label="a²" value={aSq} max={max} color="#fbbf24" />
        <Bar label="b²" value={bSq} max={max} color="#2dd4bf" />
        <Bar label="c²" value={cSq} max={max} color="#f0abfc" />
      </div>

      <div className="mt-4 flex items-stretch gap-2">
        <div
          className="flex flex-1 items-center justify-center rounded-lg py-3 font-mono text-sm"
          style={{
            background:
              "linear-gradient(90deg, rgba(251,191,36,0.18), rgba(45,212,191,0.18))",
            border: "1px solid rgba(251,191,36,0.3)",
          }}
        >
          <span className="text-amber-300">{aSq.toFixed(2)}</span>
          <span className="mx-1 text-white/50">+</span>
          <span className="text-teal-300">{bSq.toFixed(2)}</span>
        </div>
        <div className="flex items-center text-2xl font-bold text-amber-300">
          =
        </div>
        <div
          className="flex flex-1 items-center justify-center rounded-lg py-3 font-mono text-sm"
          style={{
            background: "rgba(240,171,252,0.12)",
            border: "1px solid rgba(240,171,252,0.3)",
          }}
        >
          <span className="text-fuchsia-300">{cSq.toFixed(2)}</span>
        </div>
      </div>
    </div>
  );
}

function Bar({
  label,
  value,
  max,
  color,
}: {
  label: string;
  value: number;
  max: number;
  color: string;
}) {
  const h = Math.max(8, (value / max) * 100);
  return (
    <div className="flex flex-col items-center gap-2">
      <div className="flex h-28 w-full items-end justify-center">
        <div
          className="w-full rounded-t-md transition-all duration-500 ease-out"
          style={{
            height: `${h}%`,
            background: `linear-gradient(180deg, ${color}cc, ${color}44)`,
            boxShadow: `0 0 20px ${color}55`,
          }}
        />
      </div>
      <div className="font-mono text-xs tabular-nums" style={{ color }}>
        {value.toFixed(2)}
      </div>
      <div className="text-[10px] uppercase tracking-widest text-white/40">
        {label}
      </div>
    </div>
  );
}
