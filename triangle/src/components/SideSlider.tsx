import { RotateCcw } from "lucide-react";

interface SideSliderProps {
  label: string;
  sublabel: string;
  value: number;
  onChange: (v: number) => void;
  accent: string;
  onReset: () => void;
}

export default function SideSlider({
  label,
  sublabel,
  value,
  onChange,
  accent,
  onReset,
}: SideSliderProps) {
  const percent = ((value - 1) / 9) * 100;

  return (
    <div className="group rounded-2xl border border-white/10 bg-white/[0.03] p-5 backdrop-blur-sm transition-all hover:border-white/20 hover:bg-white/[0.06]">
      <div className="flex items-center justify-between">
        <div className="flex items-baseline gap-2">
          <span
            className="font-display text-3xl italic"
            style={{ color: accent }}
          >
            {label}
          </span>
          <span className="text-xs uppercase tracking-[0.2em] text-white/40">
            {sublabel}
          </span>
        </div>
        <button
          type="button"
          onClick={onReset}
          title="重置"
          className="rounded-full p-1.5 text-white/40 transition-colors hover:bg-white/10 hover:text-white"
        >
          <RotateCcw size={14} />
        </button>
      </div>

      <div className="mt-4 flex items-center gap-4">
        <input
          type="range"
          min={1}
          max={10}
          step={0.1}
          value={value}
          onChange={(e) => onChange(parseFloat(e.target.value))}
          className="slider flex-1"
          style={
            {
              "--accent": accent,
              "--percent": `${percent}%`,
            } as React.CSSProperties
          }
        />
        <div
          className="w-16 rounded-lg border border-white/10 bg-black/30 px-2 py-1 text-center font-mono text-lg tabular-nums"
          style={{ color: accent }}
        >
          {value.toFixed(1)}
        </div>
      </div>

      <div className="mt-1 flex justify-between text-[10px] uppercase tracking-widest text-white/30">
        <span>1</span>
        <span>10</span>
      </div>
    </div>
  );
}
