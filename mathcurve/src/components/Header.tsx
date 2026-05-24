import { Sigma } from "lucide-react";

export default function Header() {
  return (
    <header className="flex items-center justify-between px-6 py-4">
      <div className="flex items-center gap-3">
        <div className="relative flex h-10 w-10 items-center justify-center rounded-xl bg-gradient-to-br from-cyan-400/30 to-violet-500/30 shadow-[0_0_20px_-4px_rgba(56,189,248,0.6)]">
          <Sigma className="h-5 w-5 text-cyan-300" />
          <div className="pointer-events-none absolute inset-0 rounded-xl ring-1 ring-inset ring-white/20" />
        </div>
        <div>
          <h1 className="text-lg font-bold tracking-tight text-slate-100">
            二次函数曲线探索器
          </h1>
          <p className="text-[11px] text-slate-400">
            交互调节 a、b、c,直观理解 y = ax² + bx + c 的几何性质
          </p>
        </div>
      </div>
      <div className="hidden items-center gap-2 text-[11px] text-slate-400 sm:flex">
        <kbd className="rounded border border-white/10 bg-white/5 px-1.5 py-0.5 font-mono text-slate-300">
          滚轮
        </kbd>
        缩放 ·
        <kbd className="rounded border border-white/10 bg-white/5 px-1.5 py-0.5 font-mono text-slate-300">
          拖拽
        </kbd>
        平移
      </div>
    </header>
  );
}
