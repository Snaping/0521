import { Maximize2, ZoomIn, ZoomOut } from "lucide-react";
import { useQuadraticStore } from "@/store/useQuadraticStore";

export default function ViewControls() {
  const view = useQuadraticStore((s) => s.view);
  const setView = useQuadraticStore((s) => s.setView);
  const resetView = useQuadraticStore((s) => s.resetView);

  return (
    <section className="flex items-center justify-between gap-3 rounded-2xl border border-white/10 bg-white/[0.03] p-4 backdrop-blur">
      <div className="flex items-center gap-3 flex-1">
        <span className="text-xs text-slate-400">缩放</span>
        <input
          type="range"
          min={6}
          max={240}
          step={1}
          value={view.scale}
          onChange={(e) => setView({ scale: parseFloat(e.target.value) })}
          className="mc-slider flex-1 appearance-none bg-transparent"
          style={{ ["--thumb" as any]: "#38bdf8" }}
          aria-label="视图缩放"
        />
        <span className="w-14 text-right font-mono text-xs text-slate-200">
          {view.scale.toFixed(0)}
        </span>
      </div>
      <div className="flex items-center gap-1.5">
        <button
          type="button"
          onClick={() => setView({ scale: Math.max(6, view.scale * 0.8) })}
          className="rounded-full border border-white/10 bg-white/5 p-2 text-slate-300 transition hover:border-sky-400/40 hover:text-sky-300"
          aria-label="缩小"
          title="缩小"
        >
          <ZoomOut className="h-4 w-4" />
        </button>
        <button
          type="button"
          onClick={() => setView({ scale: Math.min(240, view.scale / 0.8) })}
          className="rounded-full border border-white/10 bg-white/5 p-2 text-slate-300 transition hover:border-sky-400/40 hover:text-sky-300"
          aria-label="放大"
          title="放大"
        >
          <ZoomIn className="h-4 w-4" />
        </button>
        <button
          type="button"
          onClick={resetView}
          className="rounded-full border border-white/10 bg-white/5 p-2 text-slate-300 transition hover:border-sky-400/40 hover:text-sky-300"
          aria-label="重置视图"
          title="重置视图"
        >
          <Maximize2 className="h-4 w-4" />
        </button>
      </div>
    </section>
  );
}
