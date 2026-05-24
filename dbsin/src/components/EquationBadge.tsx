import { useWaveStore } from "../stores/waveStore";

export default function EquationBadge() {
  const waves = useWaveStore((s) => s.waves);
  const time = useWaveStore((s) => s.time);

  const parts = waves
    .filter((w) => w.visible)
    .map((w, i) => {
      const a = w.amplitude.toFixed(2);
      const f = w.frequency.toFixed(2);
      const p = w.phase.toFixed(2);
      return `${a}·sin(2π·${f}·t${p === "0.00" ? "" : `+${p}`})`;
    });

  const eq = parts.length
    ? `y(t) = ${parts.join("  +  ")}`
    : "y(t) = 0";

  return (
    <div className="glass relative overflow-hidden rounded-xl px-4 py-3">
      <div className="flex items-center justify-between gap-3">
        <div>
          <div className="text-[10px] tracking-[0.3em] text-slate-500">SUPERPOSITION</div>
          <div className="font-mono text-sm text-glow-cyan">{eq}</div>
        </div>
        <div className="font-mono text-xs text-slate-400">
          t = <span className="text-glow-yellow">{time.toFixed(2)}s</span>
        </div>
      </div>
    </div>
  );
}
