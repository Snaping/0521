import { useEffect, useRef } from "react";
import { useWaveStore } from "../stores/waveStore";

export default function SeismicCanvas() {
  const canvasRef = useRef<HTMLCanvasElement>(null);
  const rafRef = useRef<number | null>(null);
  const lastRef = useRef<number>(0);
  const gridOffsetRef = useRef<number>(0);
  const trailRef = useRef<ImageData | null>(null);

  const waves = useWaveStore((s) => s.waves);
  const showGrid = useWaveStore((s) => s.showGrid);
  const showComponents = useWaveStore((s) => s.showComponents);
  const playing = useWaveStore((s) => s.playing);
  const speed = useWaveStore((s) => s.speed);
  const timeRef = useRef<number>(useWaveStore.getState().time);

  const wavesRef = useRef(waves);
  const showGridRef = useRef(showGrid);
  const showCompRef = useRef(showComponents);
  const playingRef = useRef(playing);
  const speedRef = useRef(speed);

  useEffect(() => {
    wavesRef.current = waves;
  }, [waves]);
  useEffect(() => {
    showGridRef.current = showGrid;
  }, [showGrid]);
  useEffect(() => {
    showCompRef.current = showComponents;
  }, [showComponents]);
  useEffect(() => {
    playingRef.current = playing;
  }, [playing]);
  useEffect(() => {
    speedRef.current = speed;
  }, [speed]);

  useEffect(() => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const ctx = canvas.getContext("2d");
    if (!ctx) return;

    const resize = () => {
      const dpr = Math.min(2, window.devicePixelRatio || 1);
      const rect = canvas.getBoundingClientRect();
      canvas.width = Math.floor(rect.width * dpr);
      canvas.height = Math.floor(rect.height * dpr);
      ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
      trailRef.current = null;
    };
    resize();
    const ro = new ResizeObserver(resize);
    ro.observe(canvas);

    const draw = (now: number) => {
      const dt = lastRef.current ? Math.min(0.05, (now - lastRef.current) / 1000) : 0;
      lastRef.current = now;

      if (playingRef.current) {
        timeRef.current += dt * speedRef.current;
        useWaveStore.getState().setTime(timeRef.current);
      }

      gridOffsetRef.current = (gridOffsetRef.current + dt * 20 * speedRef.current) % 40;

      const w = canvas.clientWidth;
      const h = canvas.clientHeight;

      // Fade trail effect for seismic feel
      ctx.fillStyle = "rgba(5, 10, 20, 0.35)";
      ctx.fillRect(0, 0, w, h);

      // Grid
      if (showGridRef.current) {
        ctx.save();
        ctx.strokeStyle = "rgba(0, 229, 255, 0.08)";
        ctx.lineWidth = 1;
        const offset = gridOffsetRef.current;
        for (let x = -offset; x < w; x += 40) {
          ctx.beginPath();
          ctx.moveTo(x, 0);
          ctx.lineTo(x, h);
          ctx.stroke();
        }
        for (let y = 0; y < h; y += 40) {
          ctx.beginPath();
          ctx.moveTo(0, y);
          ctx.lineTo(w, y);
          ctx.stroke();
        }
        ctx.restore();
      }

      // Baseline
      ctx.strokeStyle = "rgba(255, 77, 79, 0.35)";
      ctx.lineWidth = 1;
      ctx.beginPath();
      ctx.moveTo(0, h / 2);
      ctx.lineTo(w, h / 2);
      ctx.stroke();

      const t = timeRef.current;
      const centerY = h / 2;
      const amplitudeScale = Math.min(h / 3, 120);
      const visibleWaves = wavesRef.current.filter((wv) => wv.visible);

      // Compute composite y at each sample
      const samples = Math.floor(w);
      const composite = new Float32Array(samples);
      for (let i = 0; i < samples; i++) {
        const x = i;
        let y = 0;
        for (const wv of visibleWaves) {
          const k = (2 * Math.PI * wv.frequency * x) / 180;
          y += wv.amplitude * Math.sin(k + 2 * Math.PI * wv.frequency * t + wv.phase);
        }
        composite[i] = y;
      }

      // Draw component waves
      if (showCompRef.current) {
        for (const wv of visibleWaves) {
          ctx.strokeStyle = wv.color;
          ctx.lineWidth = 1.2;
          ctx.shadowColor = wv.color;
          ctx.shadowBlur = 6;
          ctx.beginPath();
          for (let i = 0; i < samples; i++) {
            const x = i;
            const k = (2 * Math.PI * wv.frequency * x) / 180;
            const y =
              wv.amplitude *
              Math.sin(k + 2 * Math.PI * wv.frequency * t + wv.phase);
            const py = centerY - y * amplitudeScale * 0.35;
            if (i === 0) ctx.moveTo(x, py);
            else ctx.lineTo(x, py);
          }
          ctx.stroke();
        }
        ctx.shadowBlur = 0;
      }

      // Draw composite with glowing stroke
      ctx.strokeStyle = "#00e5ff";
      ctx.lineWidth = 2.2;
      ctx.shadowColor = "#00e5ff";
      ctx.shadowBlur = 12;
      ctx.beginPath();
      for (let i = 0; i < samples; i++) {
        const py = centerY - composite[i] * amplitudeScale * 0.35;
        if (i === 0) ctx.moveTo(i, py);
        else ctx.lineTo(i, py);
      }
      ctx.stroke();

      // Draw a fill under composite
      ctx.shadowBlur = 0;
      ctx.lineTo(samples - 1, centerY);
      ctx.lineTo(0, centerY);
      ctx.closePath();
      const grad = ctx.createLinearGradient(0, 0, 0, h);
      grad.addColorStop(0, "rgba(0, 229, 255, 0.25)");
      grad.addColorStop(1, "rgba(0, 229, 255, 0)");
      ctx.fillStyle = grad;
      ctx.fill();

      // Time cursor
      const cursorX = ((t * 60) % w);
      ctx.strokeStyle = "rgba(255, 181, 71, 0.8)";
      ctx.setLineDash([4, 4]);
      ctx.beginPath();
      ctx.moveTo(cursorX, 0);
      ctx.lineTo(cursorX, h);
      ctx.stroke();
      ctx.setLineDash([]);

      rafRef.current = requestAnimationFrame(draw);
    };

    rafRef.current = requestAnimationFrame(draw);

    return () => {
      if (rafRef.current) cancelAnimationFrame(rafRef.current);
      ro.disconnect();
    };
  }, []);

  return (
    <canvas
      ref={canvasRef}
      className="absolute inset-0 h-full w-full"
      aria-label="seismic canvas"
    />
  );
}
