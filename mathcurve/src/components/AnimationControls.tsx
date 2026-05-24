import { Play, Pause, FastForward, Rewind } from "lucide-react";
import { useQuadraticStore } from "@/store/useQuadraticStore";
import clsx from "clsx";

const TARGETS = [
  { key: "a", label: "动画 a", desc: "开口变化" },
  { key: "b", label: "动画 b", desc: "左右平移" },
  { key: "c", label: "动画 c", desc: "上下平移" },
] as const;

export default function AnimationControls() {
  const anim = useQuadraticStore((s) => s.animation);
  const toggleAnim = useQuadraticStore((s) => s.toggleAnim);
  const pauseAnim = useQuadraticStore((s) => s.pauseAnim);
  const setTarget = useQuadraticStore((s) => s.setAnimTarget);
  const setSpeed = useQuadraticStore((s) => s.setAnimSpeed);

  return (
    <section className="flex flex-col gap-4 rounded-2xl border border-white/10 bg-white/[0.03] p-5 backdrop-blur">
      <header className="flex items-center justify-between">
        <div>
          <h2 className="text-lg font-semibold text-slate-100">动画演示</h2>
          <p className="text-xs text-slate-400">让参数自动变化,直观感受曲线运动</p>
        </div>
        <div className="flex items-center gap-2">
          <button
            type="button"
            onClick={() => setSpeed(Math.max(0.2, anim.speed / 1.5))}
            className="rounded-full border border-white/10 bg-white/5 p-2 text-slate-300 transition hover:border-amber-400/40 hover:text-amber-300"
            aria-label="减速"
            title="减速"
          >
            <Rewind className="h-3.5 w-3.5" />
          </button>
          <button
            type="button"
            onClick={toggleAnim}
            className={clsx(
              "flex items-center gap-1.5 rounded-full px-4 py-2 text-sm font-medium transition",
              anim.playing
                ? "bg-rose-500/20 text-rose-200 shadow-[0_0_14px_-4px_rgba(244,63,94,0.8)] border border-rose-400/40"
                : "bg-emerald-500/20 text-emerald-200 shadow-[0_0_14px_-4px_rgba(16,185,129,0.8)] border border-emerald-400/40 hover:bg-emerald-500/30",
            )}
          >
            {anim.playing ? <Pause className="h-4 w-4" /> : <Play className="h-4 w-4" />}
            {anim.playing ? "暂停" : "播放"}
          </button>
          <button
            type="button"
            onClick={() => setSpeed(Math.min(8, anim.speed * 1.5))}
            className="rounded-full border border-white/10 bg-white/5 p-2 text-slate-300 transition hover:border-amber-400/40 hover:text-amber-300"
            aria-label="加速"
            title="加速"
          >
            <FastForward className="h-3.5 w-3.5" />
          </button>
        </div>
      </header>

      <div className="grid grid-cols-3 gap-2">
        {TARGETS.map((t) => {
          const active = anim.target === t.key;
          return (
            <button
              key={t.key}
              type="button"
              onClick={() => {
                setTarget(t.key);
                if (!anim.playing) pauseAnim();
              }}
              className={clsx(
                "flex flex-col items-start rounded-lg border px-3 py-2 text-left transition",
                active
                  ? "border-amber-400/50 bg-amber-400/10 text-amber-200 shadow-[0_0_14px_-4px_rgba(251,191,36,0.6)]"
                  : "border-white/10 bg-white/5 text-slate-300 hover:border-amber-400/30 hover:bg-white/10",
              )}
            >
              <span className="text-sm font-medium">{t.label}</span>
              <span className="text-[10px] text-slate-400">{t.desc}</span>
            </button>
          );
        })}
      </div>

      <div className="space-y-2">
        <div className="flex items-center justify-between text-xs text-slate-400">
          <span>速度</span>
          <span className="font-mono text-slate-200">{anim.speed.toFixed(2)} /s</span>
        </div>
        <input
          type="range"
          min={0.2}
          max={5}
          step={0.1}
          value={anim.speed}
          onChange={(e) => setSpeed(parseFloat(e.target.value))}
          className="mc-slider w-full appearance-none bg-transparent"
          style={{ ["--thumb" as any]: "#fbbf24" }}
          aria-label="动画速度"
        />
      </div>

      <div className="rounded-lg border border-white/10 bg-black/30 px-3 py-2 text-[11px] text-slate-400">
        当前目标参数:
        <span className="ml-2 font-mono text-amber-300">{anim.target}</span>
        <span className="ml-2 text-slate-500">
          · 范围 [{anim.range[0]}, {anim.range[1]}]
        </span>
      </div>
    </section>
  );
}
