import { useQuadraticStore } from "@/store/useQuadraticStore";
import {
  buildEquation,
  discriminant,
  focus,
  formatNum,
  roots,
  vertex,
} from "@/utils/math";

export default function InfoPanel() {
  const a = useQuadraticStore((s) => s.a);
  const b = useQuadraticStore((s) => s.b);
  const c = useQuadraticStore((s) => s.c);

  const v = vertex(a, b, c);
  const f = focus(a, b, c);
  const d = discriminant(a, b, c);
  const rs = roots(a, b, c);
  const isQuad = Math.abs(a) > 1e-9;
  const openDir = isQuad ? (a > 0 ? "向上 ↑" : "向下 ↓") : "—";
  const axisEq = isQuad ? `x = ${formatNum(v.x)}` : "—";
  const directrixY = isQuad ? v.y - 1 / (4 * a) : NaN;

  return (
    <section className="flex flex-col gap-4 rounded-2xl border border-white/10 bg-white/[0.03] p-5 backdrop-blur">
      <header>
        <h2 className="text-lg font-semibold text-slate-100">函数信息</h2>
        <p className="mt-1 font-mono text-base text-cyan-300">
          {buildEquation(a, b, c)}
        </p>
      </header>

      <div className="grid grid-cols-2 gap-3">
        <InfoRow label="开口方向" value={openDir} accent="#22d3ee" />
        <InfoRow
          label="顶点 V"
          value={isQuad ? `(${formatNum(v.x)}, ${formatNum(v.y)})` : "—"}
          accent="#f97316"
        />
        <InfoRow
          label="焦点 F"
          value={isQuad ? `(${formatNum(f.x)}, ${formatNum(f.y)})` : "—"}
          accent="#a78bfa"
        />
        <InfoRow
          label="对称轴"
          value={axisEq}
          accent="#fbbf24"
        />
        <InfoRow
          label="准线"
          value={isQuad ? `y = ${formatNum(directrixY)}` : "—"}
          accent="#34d399"
        />
        <InfoRow
          label="判别式 Δ"
          value={isQuad ? formatNum(d) : "—"}
          accent="#60a5fa"
        />
      </div>

      <div className="rounded-lg border border-white/10 bg-black/30 p-3">
        <div className="mb-2 text-xs uppercase tracking-wider text-slate-400">
          与 x 轴交点
        </div>
        {rs.length === 0 ? (
          <p className="text-sm text-slate-400">无实根</p>
        ) : rs.length === 1 ? (
          <p className="font-mono text-sm text-sky-200">x = {formatNum(rs[0])} (重根)</p>
        ) : (
          <p className="font-mono text-sm text-sky-200">
            x₁ = {formatNum(rs[0])}, x₂ = {formatNum(rs[1])}
          </p>
        )}
      </div>
    </section>
  );
}

function InfoRow({ label, value, accent }: { label: string; value: string; accent: string }) {
  return (
    <div className="rounded-lg border border-white/10 bg-black/30 px-3 py-2">
      <div className="text-[10px] uppercase tracking-wider text-slate-400">{label}</div>
      <div
        className="mt-0.5 font-mono text-sm"
        style={{ color: accent, textShadow: `0 0 10px ${accent}60` }}
      >
        {value}
      </div>
    </div>
  );
}
