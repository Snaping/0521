import Header from "@/components/Header";
import ControlPanel from "@/components/ControlPanel";
import AnimationControls from "@/components/AnimationControls";
import CurveCanvas from "@/components/CurveCanvas";
import InfoPanel from "@/components/InfoPanel";
import ViewControls from "@/components/ViewControls";
import { useQuadraticAnimation } from "@/hooks/useQuadraticAnimation";

export default function Home() {
  useQuadraticAnimation();

  return (
    <div className="relative min-h-screen overflow-hidden bg-[#0b1020] text-slate-200">
      <div
        className="pointer-events-none absolute inset-0 opacity-60"
        style={{
          background:
            "radial-gradient(800px 500px at 15% 10%, rgba(34, 211, 238, 0.12), transparent 60%), radial-gradient(700px 500px at 90% 90%, rgba(167, 139, 250, 0.12), transparent 60%)",
        }}
        aria-hidden
      />
      <div
        className="pointer-events-none absolute inset-0 opacity-[0.07]"
        style={{
          backgroundImage:
            "linear-gradient(rgba(255,255,255,0.6) 1px, transparent 1px), linear-gradient(90deg, rgba(255,255,255,0.6) 1px, transparent 1px)",
          backgroundSize: "48px 48px",
        }}
        aria-hidden
      />

      <div className="relative mx-auto flex min-h-screen max-w-[1400px] flex-col">
        <Header />

        <main className="grid flex-1 grid-cols-12 gap-4 px-6 pb-6">
          <aside className="col-span-12 flex flex-col gap-4 lg:col-span-4 xl:col-span-3">
            <ControlPanel />
            <AnimationControls />
          </aside>

          <section className="col-span-12 flex flex-col gap-4 lg:col-span-8 xl:col-span-6">
            <div className="relative flex-1 min-h-[420px]">
              <CurveCanvas />
            </div>
            <ViewControls />
          </section>

          <aside className="col-span-12 xl:col-span-3">
            <InfoPanel />
          </aside>
        </main>

        <footer className="px-6 py-4 text-center text-[11px] text-slate-500">
          二次函数曲线探索器 · 数学可视化 ·
          <span className="ml-1 font-mono text-slate-400">y = ax² + bx + c</span>
        </footer>
      </div>
    </div>
  );
}
