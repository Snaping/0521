import {
  Grid3X3,
  Layers,
  Pause,
  Play,
  RefreshCw,
  Sparkles,
  Waves,
} from "lucide-react";
import { useWaveStore } from "../stores/waveStore";
import { PRESETS } from "../utils/waveform";

export default function ToolBar() {
  const playing = useWaveStore((s) => s.playing);
  const speed = useWaveStore((s) => s.speed);
  const showGrid = useWaveStore((s) => s.showGrid);
  const showComponents = useWaveStore((s) => s.showComponents);
  const preset = useWaveStore((s) => s.preset);

  const togglePlay = useWaveStore((s) => s.togglePlay);
  const reset = useWaveStore((s) => s.reset);
  const setSpeed = useWaveStore((s) => s.setSpeed);
  const setShowGrid = useWaveStore((s) => s.setShowGrid);
  const setShowComponents = useWaveStore((s) => s.setShowComponents);
  const loadPreset = useWaveStore((s) => s.loadPreset);

  return (
    <div className="glass flex flex-wrap items-center gap-2 rounded-2xl px-3 py-3">
      <button
        type="button"
        onClick={togglePlay}
        className={`inline-flex items-center gap-1.5 rounded-full px-3 py-1.5 text-xs font-medium transition ${
          playing
            ? "bg-glow-red/20 text-glow-red shadow-glowred"
            : "bg-glow-cyan/20 text-glow-cyan shadow-glowcyan"
        }`}
      >
        {playing ? <Pause size={14} /> : <Play size={14} />}
        {playing ? "暂停" : "播放"}
      </button>
      <button
        type="button"
        onClick={reset}
        className="inline-flex items-center gap-1.5 rounded-full border border-white/10 bg-white/5 px-3 py-1.5 text-xs text-slate-300 hover:bg-white/10"
      >
        <RefreshCw size={14} /> 重置
      </button>

      <div className="mx-1 h-6 w-px bg-white/10" />

      <div className="flex items-center gap-2 rounded-full bg-white/5 px-2 py-1">
        <span className="text-[10px] tracking-widest text-slate-500">SPEED</span>
        <div className="flex items-center gap-1">
          {[0.25, 0.5, 1, 1.5, 2].map((v) => (
            <button
              key={v}
              type="button"
              onClick={() => setSpeed(v)}
              className={`rounded-full px-2 py-0.5 text-[11px] font-mono transition ${
                Math.abs(speed - v) < 0.01
                  ? "bg-glow-cyan/25 text-glow-cyan shadow-glowcyan"
                  : "text-slate-400 hover:bg-white/10"
              }`}
            >
              {v}x
            </button>
          ))}
        </div>
      </div>

      <div className="mx-1 h-6 w-px bg-white/10" />

      <button
        type="button"
        onClick={() => setShowGrid(!showGrid)}
        className={`inline-flex items-center gap-1.5 rounded-full px-3 py-1.5 text-xs transition ${
          showGrid
            ? "bg-glow-cyan/20 text-glow-cyan shadow-glowcyan"
            : "bg-white/5 text-slate-400 hover:bg-white/10"
        }`}
      >
        <Grid3X3 size={14} /> 网格
      </button>
      <button
        type="button"
        onClick={() => setShowComponents(!showComponents)}
        className={`inline-flex items-center gap-1.5 rounded-full px-3 py-1.5 text-xs transition ${
          showComponents
            ? "bg-glow-cyan/20 text-glow-cyan shadow-glowcyan"
            : "bg-white/5 text-slate-400 hover:bg-white/10"
        }`}
      >
        <Layers size={14} /> 分波
      </button>

      <div className="ml-auto flex items-center gap-2">
        <Sparkles size={14} className="text-glow-yellow" />
        <span className="text-[10px] tracking-widest text-slate-500">PRESET</span>
        <select
          value={preset}
          onChange={(e) => loadPreset(e.target.value)}
          className="rounded-full border border-glow-yellow/30 bg-abyssal-800 px-3 py-1 text-xs text-glow-yellow focus:outline-none focus:ring-1 focus:ring-glow-yellow/60"
        >
          {PRESETS.map((p) => (
            <option key={p.id} value={p.id}>
              {p.name}
            </option>
          ))}
        </select>
      </div>
    </div>
  );
}
