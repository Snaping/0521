import { useEffect, useMemo, useRef, useState } from "react";
import { useQuadraticStore } from "@/store/useQuadraticStore";
import { focus, sampleCurve, vertex } from "@/utils/math";

const COLORS = {
  bg: "#0b1020",
  grid: "#1b2349",
  gridMajor: "#2a3566",
  axis: "#94a3b8",
  axisLabel: "#cbd5e1",
  curve: "#22d3ee",
  curveShadow: "rgba(34, 211, 238, 0.35)",
  vertex: "#f97316",
  focus: "#a78bfa",
  axisOfSym: "#fbbf24",
  directrix: "#34d399",
  yIntercept: "#f472b6",
  roots: "#60a5fa",
  text: "#e2e8f0",
};

function niceStep(range: number, targetTicks: number): number {
  const raw = range / targetTicks;
  const pow = Math.pow(10, Math.floor(Math.log10(raw)));
  const n = raw / pow;
  let step;
  if (n < 1.5) step = 1;
  else if (n < 3) step = 2;
  else if (n < 7) step = 5;
  else step = 10;
  return step * pow;
}

export default function CurveCanvas() {
  const canvasRef = useRef<HTMLCanvasElement | null>(null);
  const containerRef = useRef<HTMLDivElement | null>(null);
  const a = useQuadraticStore((s) => s.a);
  const b = useQuadraticStore((s) => s.b);
  const c = useQuadraticStore((s) => s.c);
  const view = useQuadraticStore((s) => s.view);
  const setView = useQuadraticStore((s) => s.setView);
  const [dims, setDims] = useState({ w: 600, h: 500 });
  const [hover, setHover] = useState<{ x: number; y: number } | null>(null);
  const draggingRef = useRef<{ sx: number; sy: number; ox: number; oy: number } | null>(null);

  useEffect(() => {
    const el = containerRef.current;
    if (!el) return;
    const ro = new ResizeObserver((entries) => {
      for (const e of entries) {
        const { width, height } = e.contentRect;
        setDims({ w: Math.max(100, Math.floor(width)), h: Math.max(100, Math.floor(height)) });
      }
    });
    ro.observe(el);
    return () => ro.disconnect();
  }, []);

  const transform = useMemo(() => {
    const { w, h } = dims;
    const scale = view.scale;
    const originX = w / 2 + view.offsetX;
    const originY = h / 2 - view.offsetY;
    const worldToScreen = (x: number, y: number) => ({
      sx: originX + x * scale,
      sy: originY - y * scale,
    });
    const screenToWorld = (sx: number, sy: number) => ({
      x: (sx - originX) / scale,
      y: (originY - sy) / scale,
    });
    return { originX, originY, scale, worldToScreen, screenToWorld };
  }, [dims, view]);

  useEffect(() => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const dpr = window.devicePixelRatio || 1;
    canvas.width = dims.w * dpr;
    canvas.height = dims.h * dpr;
    canvas.style.width = `${dims.w}px`;
    canvas.style.height = `${dims.h}px`;
    const ctx = canvas.getContext("2d");
    if (!ctx) return;
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);

    ctx.fillStyle = COLORS.bg;
    ctx.fillRect(0, 0, dims.w, dims.h);

    const { worldToScreen, scale } = transform;
    const leftWorld = transform.screenToWorld(0, 0).x;
    const rightWorld = transform.screenToWorld(dims.w, 0).x;
    const topWorld = transform.screenToWorld(0, dims.h).y;
    const bottomWorld = transform.screenToWorld(0, 0).y;

    const stepMajor = niceStep(rightWorld - leftWorld, 8);
    const stepMinor = stepMajor / 5;

    ctx.strokeStyle = COLORS.grid;
    ctx.lineWidth = 1;
    ctx.beginPath();
    const startXMinor = Math.ceil(leftWorld / stepMinor) * stepMinor;
    for (let x = startXMinor; x <= rightWorld; x += stepMinor) {
      const p = worldToScreen(x, 0);
      ctx.moveTo(p.sx, 0);
      ctx.lineTo(p.sx, dims.h);
    }
    const startYMinor = Math.ceil(bottomWorld / stepMinor) * stepMinor;
    for (let y = startYMinor; y <= topWorld; y += stepMinor) {
      const p = worldToScreen(0, y);
      ctx.moveTo(0, p.sy);
      ctx.lineTo(dims.w, p.sy);
    }
    ctx.stroke();

    ctx.strokeStyle = COLORS.gridMajor;
    ctx.lineWidth = 1;
    ctx.beginPath();
    const startXMajor = Math.ceil(leftWorld / stepMajor) * stepMajor;
    for (let x = startXMajor; x <= rightWorld; x += stepMajor) {
      const p = worldToScreen(x, 0);
      ctx.moveTo(p.sx, 0);
      ctx.lineTo(p.sx, dims.h);
    }
    const startYMajor = Math.ceil(bottomWorld / stepMajor) * stepMajor;
    for (let y = startYMajor; y <= topWorld; y += stepMajor) {
      const p = worldToScreen(0, y);
      ctx.moveTo(0, p.sy);
      ctx.lineTo(dims.w, p.sy);
    }
    ctx.stroke();

    ctx.strokeStyle = COLORS.axis;
    ctx.lineWidth = 1.5;
    ctx.beginPath();
    const originScreen = worldToScreen(0, 0);
    ctx.moveTo(0, Math.max(0, Math.min(dims.h, originScreen.sy)));
    ctx.lineTo(dims.w, Math.max(0, Math.min(dims.h, originScreen.sy)));
    ctx.moveTo(Math.max(0, Math.min(dims.w, originScreen.sx)), 0);
    ctx.lineTo(Math.max(0, Math.min(dims.w, originScreen.sx)), dims.h);
    ctx.stroke();

    ctx.fillStyle = COLORS.axisLabel;
    ctx.font = "12px 'JetBrains Mono', ui-monospace, monospace";
    ctx.textAlign = "center";
    ctx.textBaseline = "top";
    for (let x = startXMajor; x <= rightWorld; x += stepMajor) {
      if (Math.abs(x) < stepMajor * 0.01) continue;
      const p = worldToScreen(x, 0);
      const labelY = Math.max(2, Math.min(dims.h - 14, p.sy + 4));
      ctx.fillText(formatTick(x), p.sx, labelY);
    }
    ctx.textAlign = "right";
    ctx.textBaseline = "middle";
    for (let y = startYMajor; y <= topWorld; y += stepMajor) {
      if (Math.abs(y) < stepMajor * 0.01) continue;
      const p = worldToScreen(0, y);
      const labelX = Math.max(24, Math.min(dims.w - 4, p.sx - 6));
      ctx.fillText(formatTick(y), labelX, p.sy);
    }

    ctx.fillStyle = COLORS.text;
    ctx.font = "13px 'Noto Sans SC', sans-serif";
    ctx.textAlign = "right";
    ctx.textBaseline = "bottom";
    ctx.fillText("x", dims.w - 6, Math.max(14, Math.min(dims.h - 6, originScreen.sy - 4)));
    ctx.textAlign = "left";
    ctx.textBaseline = "top";
    ctx.fillText("y", Math.max(4, Math.min(dims.w - 20, originScreen.sx + 6)), 6);

    const samples = sampleCurve(a, b, c, leftWorld - 1, rightWorld + 1, Math.max(200, Math.floor(dims.w)));

    ctx.save();
    ctx.shadowColor = COLORS.curveShadow;
    ctx.shadowBlur = 12;
    ctx.strokeStyle = COLORS.curve;
    ctx.lineWidth = 2.5;
    ctx.beginPath();
    let started = false;
    for (let i = 0; i < samples.length; i++) {
      const p = worldToScreen(samples[i].x, samples[i].y);
      if (p.sy < -1e5 || p.sy > dims.h + 1e5) {
        started = false;
        continue;
      }
      if (!started) {
        ctx.moveTo(p.sx, p.sy);
        started = true;
      } else {
        ctx.lineTo(p.sx, p.sy);
      }
    }
    ctx.stroke();
    ctx.restore();

    if (Math.abs(a) > 1e-9) {
      const v = vertex(a, b, c);
      if (isFinite(v.x) && isFinite(v.y)) {
        const vs = worldToScreen(v.x, v.y);
        ctx.save();
        ctx.strokeStyle = COLORS.axisOfSym;
        ctx.setLineDash([6, 6]);
        ctx.lineWidth = 1.5;
        ctx.beginPath();
        ctx.moveTo(vs.sx, 0);
        ctx.lineTo(vs.sx, dims.h);
        ctx.stroke();
        ctx.restore();

        ctx.fillStyle = COLORS.vertex;
        ctx.strokeStyle = "#fff7ed";
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.arc(vs.sx, vs.sy, 6, 0, Math.PI * 2);
        ctx.fill();
        ctx.stroke();
        ctx.fillStyle = COLORS.text;
        ctx.font = "12px 'JetBrains Mono', ui-monospace, monospace";
        ctx.textAlign = "left";
        ctx.textBaseline = "bottom";
        ctx.fillText(`V(${v.x.toFixed(2)}, ${v.y.toFixed(2)})`, vs.sx + 10, vs.sy - 4);
      }

      const f = focus(a, b, c);
      if (isFinite(f.x) && isFinite(f.y)) {
        const fs = worldToScreen(f.x, f.y);
        ctx.fillStyle = COLORS.focus;
        ctx.strokeStyle = "#ede9fe";
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.arc(fs.sx, fs.sy, 5, 0, Math.PI * 2);
        ctx.fill();
        ctx.stroke();
        ctx.fillStyle = COLORS.text;
        ctx.font = "12px 'JetBrains Mono', ui-monospace, monospace";
        ctx.textAlign = "left";
        ctx.textBaseline = "top";
        ctx.fillText(`F(${f.x.toFixed(2)}, ${f.y.toFixed(2)})`, fs.sx + 10, fs.sy + 6);
      }
    }

    const yInt = c;
    const yIntS = worldToScreen(0, yInt);
    if (yIntS.sy > 0 && yIntS.sy < dims.h) {
      ctx.fillStyle = COLORS.yIntercept;
      ctx.beginPath();
      ctx.arc(yIntS.sx, yIntS.sy, 4, 0, Math.PI * 2);
      ctx.fill();
    }

    if (hover) {
      const p = worldToScreen(hover.x, hover.y);
      ctx.fillStyle = "rgba(148, 163, 184, 0.18)";
      ctx.beginPath();
      ctx.arc(p.sx, p.sy, 5, 0, Math.PI * 2);
      ctx.fill();
      ctx.fillStyle = COLORS.text;
      ctx.font = "12px 'JetBrains Mono', ui-monospace, monospace";
      ctx.textAlign = "left";
      ctx.textBaseline = "top";
      ctx.fillText(`(${hover.x.toFixed(2)}, ${hover.y.toFixed(2)})`, p.sx + 10, p.sy + 8);
    }

    void scale;
  }, [a, b, c, dims, transform, hover]);

  function onWheel(e: React.WheelEvent<HTMLDivElement>) {
    e.preventDefault();
    const rect = (e.currentTarget as HTMLDivElement).getBoundingClientRect();
    const mx = e.clientX - rect.left;
    const my = e.clientY - rect.top;
    const { screenToWorld } = transform;
    const worldPt = screenToWorld(mx, my);
    const factor = Math.exp(-e.deltaY * 0.0015);
    const newScale = Math.max(6, Math.min(400, view.scale * factor));
    const ratio = newScale / view.scale;
    const newOffsetX = view.offsetX + (worldPt.x * view.scale - worldPt.x * newScale);
    const newOffsetY = view.offsetY - (worldPt.y * view.scale - worldPt.y * newScale);
    setView({ scale: newScale, offsetX: newOffsetX, offsetY: newOffsetY });
  }

  function onPointerDown(e: React.PointerEvent<HTMLDivElement>) {
    (e.currentTarget as HTMLDivElement).setPointerCapture(e.pointerId);
    draggingRef.current = {
      sx: e.clientX,
      sy: e.clientY,
      ox: view.offsetX,
      oy: view.offsetY,
    };
  }

  function onPointerMove(e: React.PointerEvent<HTMLDivElement>) {
    const rect = (e.currentTarget as HTMLDivElement).getBoundingClientRect();
    const sx = e.clientX - rect.left;
    const sy = e.clientY - rect.top;
    const w = transform.screenToWorld(sx, sy);
    setHover(w);
    if (draggingRef.current) {
      const d = draggingRef.current;
      setView({
        offsetX: d.ox + (e.clientX - d.sx),
        offsetY: d.oy - (e.clientY - d.sy),
      });
    }
  }

  function onPointerUp(e: React.PointerEvent<HTMLDivElement>) {
    draggingRef.current = null;
    try {
      (e.currentTarget as HTMLDivElement).releasePointerCapture(e.pointerId);
    } catch {
      /* ignore */
    }
  }

  function onPointerLeave() {
    setHover(null);
  }

  return (
    <div
      ref={containerRef}
      className="relative h-full w-full overflow-hidden rounded-2xl border border-white/10 bg-[#0b1020] shadow-[0_0_40px_-10px_rgba(56,189,248,0.25)]"
      onWheel={onWheel}
      onPointerDown={onPointerDown}
      onPointerMove={onPointerMove}
      onPointerUp={onPointerUp}
      onPointerLeave={onPointerLeave}
    >
      <canvas ref={canvasRef} className="block h-full w-full cursor-grab active:cursor-grabbing" />
      <div className="pointer-events-none absolute left-3 top-3 flex flex-wrap gap-2 text-xs">
        <LegendDot color={COLORS.curve} label="抛物线" />
        <LegendDot color={COLORS.vertex} label="顶点 V" />
        <LegendDot color={COLORS.focus} label="焦点 F" />
        <LegendDot color={COLORS.axisOfSym} label="对称轴" dashed />
      </div>
      <div className="pointer-events-none absolute bottom-3 right-3 rounded-lg border border-white/10 bg-black/40 px-2 py-1 font-mono text-[11px] text-slate-300 backdrop-blur">
        滚轮缩放 · 拖拽平移
      </div>
    </div>
  );
}

function LegendDot({ color, label, dashed }: { color: string; label: string; dashed?: boolean }) {
  return (
    <div className="flex items-center gap-1.5 rounded-md border border-white/10 bg-black/40 px-2 py-1 text-slate-200 backdrop-blur">
      {dashed ? (
        <span
          className="inline-block h-0 w-5"
          style={{ borderTop: `2px dashed ${color}` }}
        />
      ) : (
        <span className="inline-block h-2.5 w-2.5 rounded-full" style={{ background: color }} />
      )}
      <span>{label}</span>
    </div>
  );
}

function formatTick(v: number): string {
  if (Math.abs(v) < 1e-9) return "0";
  const abs = Math.abs(v);
  if (abs >= 100) return v.toFixed(0);
  if (abs >= 10) return v.toFixed(1);
  const r = Number(v.toFixed(3));
  return Object.is(r, -0) ? "0" : String(r);
}
