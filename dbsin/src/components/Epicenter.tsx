import { useEffect, useRef } from "react";
import { useWaveStore } from "../stores/waveStore";

export default function Epicenter() {
  const amplitude = useWaveStore((s) =>
    s.waves.reduce((sum, w) => sum + (w.visible ? w.amplitude : 0), 0)
  );
  const ringRef = useRef<HTMLDivElement>(null);
  const dotRef = useRef<HTMLDivElement>(null);

  useEffect(() => {
    const scale = 0.6 + Math.min(2.5, amplitude * 0.8);
    if (ringRef.current) {
      ringRef.current.style.setProperty("--ring-scale", String(scale));
    }
    if (dotRef.current) {
      dotRef.current.style.boxShadow = `0 0 ${10 + amplitude * 6}px rgba(255,77,79,${Math.min(0.9, 0.4 + amplitude * 0.2)})`;
    }
  }, [amplitude]);

  return (
    <div className="pointer-events-none absolute left-4 top-4 z-10 flex items-center gap-3">
      <div className="relative h-16 w-16">
        <div
          ref={ringRef}
          className="absolute inset-0 rounded-full border-2 border-glow-red/60"
          style={{
            animation: `pulseRing ${Math.max(1.2, 2.4 - amplitude * 0.4)}s ease-out infinite`,
          }}
        />
        <div
          className="absolute inset-0 rounded-full border border-glow-red/40"
          style={{
            animation: `pulseRing ${Math.max(1.8, 3.2 - amplitude * 0.4)}s ease-out infinite`,
            animationDelay: "0.4s",
          }}
        />
        <div
          ref={dotRef}
          className="absolute left-1/2 top-1/2 h-3 w-3 -translate-x-1/2 -translate-y-1/2 rounded-full bg-glow-red animate-breath"
        />
      </div>
      <div className="font-mono text-xs text-slate-400">
        <div className="text-[10px] tracking-[0.3em] text-slate-500">EPICENTER</div>
        <div className="text-glow-red">震中监测 · ACTIVE</div>
      </div>
    </div>
  );
}
