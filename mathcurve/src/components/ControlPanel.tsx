import { useQuadraticStore, PARAM_RANGES } from "@/store/useQuadraticStore";
import { RotateCcw } from "lucide-react";
import clsx from "clsx";

interface Props {
  name: "a" | "b" | "c";
  label: string;
  hint: string;
  accent: string;
}

function ParamSlider({ name, label, hint, accent }: Props) {
  const value = useQuadraticStore((s) => s[name]);
  const set = useQuadraticStore((s) =>
    name === "a" ? s.setA : name === "b" ? s.setB : s.setC,
  );
  const [lo, hi] = PARAM_RANGES[name];

  return (
    <div className="space-y-2">
      <div className="flex items-baseline justify-between">
        <div className="flex items-baseline gap-2">
          <span
            className="font-mono text-lg font-bold"
            style={{ color: accent, textShadow: `0 0 12px ${accent}80` }}
          >
            {label}
          </span>
          <span className="text-xs text-slate-400">{hint}</span>
        </div>
        <div className="flex items-center gap-2">
          <input
            type="number"
            value={Number(value.toFixed(2))}
            step={0.1}
            min={lo}
            max={hi}
            onChange={(e) => set(parseFloat(e.target.value) || 0)}
            className="w-20 rounded-md border border-white/10 bg-black/40 px-2 py-1 text-right font-mono text-sm text-slate-100 outline-none focus:border-sky-400/50"
            aria-label={`${name} 数值输入`}
          />
        </div>
      </div>
      <div className="relative">
        <div
          className="pointer-events-none absolute top-1/2 left-0 h-1 w-full -translate-y-1/2 rounded-full bg-white/5"
          aria-hidden
        />
        <div
          className="pointer-events-none absolute top-1/2 left-0 h-1 -translate-y-1/2 rounded-full"
          style={{
            width: `${((value - lo) / (hi - lo)) * 100}%`,
            background: `linear-gradient(90deg, ${accent}60, ${accent})`,
            boxShadow: `0 0 10px ${accent}60`,
          }}
          aria-hidden
        />
        <input
          type="range"
          min={lo}
          max={hi}
          step={0.1}
          value={value}
          onChange={(e) => set(parseFloat(e.target.value))}
          className="mc-slider relative w-full appearance-none bg-transparent"
          style={{ ["--thumb" as any]: accent }}
          aria-label={`${name} 参数滑杆`}
        />
      </div>
    </div>
  );
}

interface Preset {
  label: string;
  a: number;
  b: number;
  c: number;
  desc: string;
}

const PRESETS: Preset[] = [
  { label: "y = x²", a: 1, b: 0, c: 0, desc: "标准开口向上" },
  { label: "y = -x²", a: -1, b: 0, c: 0, desc: "开口向下" },
  { label: "y = 2x²", a: 2, b: 0, c: 0, desc: "窄口" },
  { label: "y = 0.5x²", a: 0.5, b: 0, c: 0, desc: "宽口" },
  { label: "y = x² + 2x + 1", a: 1, b: 2, c: 1, desc: "完全平方" },
  { label: "y = x² - 4", a: 1, b: 0, c: -4, desc: "上下平移" },
];

export default function ControlPanel() {
  const setParams = useQuadraticStore((s) => s.setParams);
  const reset = useQuadraticStore((s) => s.reset);
  const { a, b, c } = useQuadraticStore();

  return (
    <section className="flex h-full flex-col gap-5 rounded-2xl border border-white/10 bg-white/[0.03] p-5 backdrop-blur">
      <header className="flex items-center justify-between">
        <div>
          <h2 className="text-lg font-semibold text-slate-100">参数控制</h2>
          <p className="text-xs text-slate-400">拖动滑杆或输入数值实时观察曲线变化</p>
        </div>
        <button
          type="button"
          onClick={reset}
          className="group flex items-center gap-1.5 rounded-full border border-white/10 bg-white/5 px-3 py-1.5 text-xs text-slate-300 transition hover:border-sky-400/40 hover:bg-sky-400/10 hover:text-sky-300"
        >
          <RotateCcw className="h-3.5 w-3.5 transition group-hover:rotate-180" />
          重置
        </button>
      </header>

      <div className="space-y-4">
        <ParamSlider
          name="a"
          label="a"
          hint="控制开口方向与宽窄"
          accent="#22d3ee"
        />
        <ParamSlider
          name="b"
          label="b"
          hint="控制左右平移"
          accent="#fbbf24"
        />
        <ParamSlider
          name="c"
          label="c"
          hint="控制 y 轴截距"
          accent="#a78bfa"
        />
      </div>

      <div className="h-px w-full bg-gradient-to-r from-transparent via-white/10 to-transparent" />

      <div className="space-y-2">
        <h3 className="text-sm font-medium text-slate-200">预设曲线</h3>
        <div className="grid grid-cols-2 gap-2">
          {PRESETS.map((p) => {
            const active = a === p.a && b === p.b && c === p.c;
            return (
              <button
                key={p.label}
                type="button"
                onClick={() => setParams(p.a, p.b, p.c)}
                className={clsx(
                  "group flex flex-col items-start rounded-lg border px-3 py-2 text-left transition",
                  active
                    ? "border-sky-400/50 bg-sky-400/10 text-sky-200 shadow-[0_0_14px_-4px_rgba(56,189,248,0.6)]"
                    : "border-white/10 bg-white/5 text-slate-300 hover:border-sky-400/30 hover:bg-white/10",
                )}
              >
                <span className="font-mono text-sm">{p.label}</span>
                <span className="text-[10px] text-slate-400 group-hover:text-slate-300">
                  {p.desc}
                </span>
              </button>
            );
          })}
        </div>
      </div>
    </section>
  );
}
