import { useTriangle } from "@/hooks/useTriangle";

export default function FormulaPanel() {
  const { a, b, c, aSq, bSq, cSq, sumAB } = useTriangle();
  const diff = Math.abs(sumAB - cSq);
  const verified = diff < 0.01;

  return (
    <div className="relative overflow-hidden rounded-2xl border border-white/10 bg-gradient-to-br from-amber-500/[0.07] via-white/[0.02] to-teal-400/[0.07] p-6 backdrop-blur-sm">
      <div className="pointer-events-none absolute -right-12 -top-12 h-40 w-40 rounded-full bg-amber-400/10 blur-3xl" />
      <div className="pointer-events-none absolute -bottom-12 -left-12 h-40 w-40 rounded-full bg-teal-400/10 blur-3xl" />

      <div className="relative">
        <div className="mb-3 text-xs uppercase tracking-[0.3em] text-white/40">
          勾股定理
        </div>

        <div className="flex flex-wrap items-end justify-center gap-x-2 gap-y-2 font-mono text-2xl tabular-nums sm:text-3xl">
          <Term label="a²" value={aSq} color="#fbbf24" />
          <span className="text-white/50">+</span>
          <Term label="b²" value={bSq} color="#2dd4bf" />
          <span
            className={`px-2 text-4xl font-bold transition-colors ${
              verified ? "text-amber-300" : "text-white/40"
            }`}
          >
            =
          </span>
          <Term label="c²" value={cSq} color="#f0abfc" />
        </div>

        <div className="mt-5 flex flex-wrap items-center justify-center gap-x-6 gap-y-1 text-sm text-white/60">
          <span>
            <span className="text-white/40">c = √(</span>
            <span className="text-amber-300">{a.toFixed(1)}²</span>
            <span className="text-white/40"> + </span>
            <span className="text-teal-300">{b.toFixed(1)}²</span>
            <span className="text-white/40">) =</span>{" "}
            <span className="font-mono text-fuchsia-300">
              {c.toFixed(3)}
            </span>
          </span>
        </div>

        <div className="mt-4 flex items-center justify-center gap-2 text-xs">
          <span
            className={`inline-block h-1.5 w-1.5 rounded-full ${
              verified ? "animate-pulse bg-emerald-400" : "bg-white/30"
            }`}
          />
          <span
            className={`uppercase tracking-[0.25em] ${
              verified ? "text-emerald-300" : "text-white/50"
            }`}
          >
            {verified ? "等式成立 ✓" : `误差 ${diff.toExponential(2)}`}
          </span>
        </div>
      </div>
    </div>
  );
}

function Term({
  label,
  value,
  color,
}: {
  label: string;
  value: number;
  color: string;
}) {
  return (
    <div className="flex items-baseline gap-1.5">
      <span style={{ color }} className="text-white/40">
        {label} =
      </span>
      <span style={{ color }} className="font-bold">
        {value.toFixed(2)}
      </span>
    </div>
  );
}
