import { Activity, Radar } from "lucide-react";
import SeismicCanvas from "../components/SeismicCanvas";
import WaveControls from "../components/WaveControls";
import ToolBar from "../components/ToolBar";
import EquationBadge from "../components/EquationBadge";
import Epicenter from "../components/Epicenter";
import { PRESETS } from "../utils/waveform";
import { useWaveStore } from "../stores/waveStore";

export default function Home() {
  const preset = useWaveStore((s) => s.preset);
  const presetInfo = PRESETS.find((p) => p.id === preset) ?? PRESETS[0];

  return (
    <div className="relative min-h-screen w-full overflow-hidden bg-abyssal-900 text-slate-200">
      {/* Ambient background */}
      <div
        aria-hidden
        className="pointer-events-none absolute inset-0"
        style={{
          background:
            "radial-gradient(1200px 600px at 20% 10%, rgba(0,229,255,0.12), transparent 60%), radial-gradient(900px 500px at 85% 90%, rgba(255,77,79,0.12), transparent 60%), radial-gradient(600px 400px at 70% 30%, rgba(255,181,71,0.08), transparent 60%)",
        }}
      />

      <div className="relative mx-auto flex min-h-screen max-w-[1400px] flex-col gap-5 px-5 py-6 lg:px-8 lg:py-8">
        {/* Header */}
        <header className="flex flex-wrap items-center justify-between gap-3">
          <div className="flex items-center gap-3">
            <div className="relative">
              <div className="absolute inset-0 animate-pulse rounded-xl bg-glow-cyan/30 blur-lg" />
              <div className="relative flex h-11 w-11 items-center justify-center rounded-xl border border-glow-cyan/40 bg-abyssal-800 shadow-glowcyan">
                <Activity className="text-glow-cyan" size={22} />
              </div>
            </div>
            <div>
              <h1 className="font-display text-xl tracking-widest text-glow-cyan md:text-2xl">
                SEISMIC <span className="text-glow-red">WAVE</span> LAB
              </h1>
              <p className="text-xs text-slate-400">
                正弦波叠加动画 · 傅里叶合成 · 地震波可视化
              </p>
            </div>
          </div>
          <div className="flex items-center gap-2">
            <span className="chip">
              <Radar size={10} /> {presetInfo.name}
            </span>
            <span className="chip" style={{ borderColor: "rgba(255,77,79,0.4)", color: "#fca5a5", background: "rgba(255,77,79,0.08)" }}>
              {presetInfo.description}
            </span>
          </div>
        </header>

        {/* Toolbar */}
        <ToolBar />

        {/* Main grid */}
        <div className="grid flex-1 grid-cols-1 gap-5 lg:grid-cols-[1fr_380px]">
          {/* Canvas panel */}
          <section className="relative overflow-hidden rounded-2xl border border-glow-cyan/15 bg-abyssal-800/40 shadow-[0_0_40px_rgba(0,229,255,0.08)] noise scanlines">
            <div className="relative aspect-[16/10] w-full lg:aspect-auto lg:h-[560px]">
              <Epicenter />
              <SeismicCanvas />
              {/* Right side label */}
              <div className="pointer-events-none absolute bottom-3 right-4 font-mono text-[10px] tracking-[0.3em] text-slate-500">
                AMPLITUDE · 振幅
              </div>
              <div className="pointer-events-none absolute left-1/2 top-3 -translate-x-1/2 font-mono text-[10px] tracking-[0.3em] text-slate-500">
                TIME AXIS · 时间轴 →
              </div>
            </div>
            <div className="mt-3 px-4 pb-4">
              <EquationBadge />
            </div>
          </section>

          {/* Controls panel */}
          <aside className="flex flex-col gap-4">
            <div className="glass rounded-2xl p-4">
              <WaveControls />
            </div>
            <div className="glass rounded-2xl p-4">
              <h3 className="mb-2 font-display text-sm tracking-widest text-slate-200">
                说明
              </h3>
              <ul className="space-y-1.5 text-xs leading-relaxed text-slate-400">
                <li>• 每个分波可独立调节 <span className="text-glow-cyan">振幅 A</span>、<span className="text-glow-cyan">频率 f</span>、<span className="text-glow-cyan">相位 φ</span>。</li>
                <li>• 合成波形 <span className="text-glow-cyan">y(t)</span> 等于所有分波的代数和。</li>
                <li>• 关闭 <span className="text-glow-yellow">分波</span> 只显示合成波。</li>
                <li>• 切换 <span className="text-glow-yellow">预设</span> 可一键加载典型地震波形。</li>
              </ul>
            </div>
          </aside>
        </div>

        <footer className="text-center font-mono text-[10px] tracking-[0.3em] text-slate-600">
          SEISMIC WAVE LAB · SINUSOID SUPERPOSITION VISUALIZER
        </footer>
      </div>
    </div>
  );
}
