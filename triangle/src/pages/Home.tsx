import { useTriangle } from "@/hooks/useTriangle";
import { RotateCcw, Sigma, Ruler } from "lucide-react";
import TriangleCanvas from "@/components/TriangleCanvas";
import SideSlider from "@/components/SideSlider";
import FormulaPanel from "@/components/FormulaPanel";
import AreaCompare from "@/components/AreaCompare";

export default function Home() {
  const { a, b, setA, setB, reset } = useTriangle();

  return (
    <div className="relative min-h-screen overflow-hidden bg-[#0a0820] text-white">
      <div
        className="pointer-events-none absolute inset-0 opacity-30"
        style={{
          backgroundImage:
            "radial-gradient(ellipse at top, rgba(251,191,36,0.12), transparent 60%), radial-gradient(ellipse at bottom, rgba(45,212,191,0.10), transparent 60%)",
        }}
      />

      <header className="relative z-10 border-b border-white/5">
        <div className="mx-auto flex max-w-7xl items-center justify-between px-6 py-5">
          <div className="flex items-center gap-3">
            <div className="grid h-9 w-9 place-items-center rounded-lg bg-gradient-to-br from-amber-400 to-teal-400 text-[#0a0820]">
              <Sigma size={18} />
            </div>
            <div>
              <div className="font-display text-xl leading-none">
                Pythagoras
              </div>
              <div className="mt-0.5 text-[10px] uppercase tracking-[0.25em] text-white/40">
                Visualizer
              </div>
            </div>
          </div>

          <button
            type="button"
            onClick={reset}
            className="flex items-center gap-2 rounded-full border border-white/10 bg-white/[0.04] px-4 py-1.5 text-xs uppercase tracking-[0.2em] text-white/70 transition-all hover:border-amber-400/40 hover:bg-amber-400/10 hover:text-amber-300"
          >
            <RotateCcw size={12} />
            Reset
          </button>
        </div>
      </header>

      <main className="relative z-10 mx-auto max-w-7xl px-6 py-10">
        <div className="mb-8 flex flex-col items-center text-center">
          <div className="mb-3 inline-flex items-center gap-2 rounded-full border border-white/10 bg-white/[0.03] px-4 py-1 text-[10px] uppercase tracking-[0.3em] text-white/50">
            <Ruler size={12} />
            Interactive Geometry
          </div>
          <h1 className="font-display text-5xl leading-tight sm:text-6xl">
            <span className="bg-gradient-to-r from-amber-300 via-white to-teal-300 bg-clip-text text-transparent">
              勾股定理
            </span>
            <span className="ml-3 font-display italic text-white/80">
              a² + b² = c²
            </span>
          </h1>
          <p className="mt-4 max-w-2xl text-sm text-white/50">
            拖动下方滑块调整直角边，观察三条边上的正方形面积如何印证永恒的几何真理。
          </p>
        </div>

        <div className="grid grid-cols-1 gap-6 lg:grid-cols-5">
          <div className="lg:col-span-3">
            <TriangleCanvas />
          </div>

          <div className="space-y-6 lg:col-span-2">
            <div className="space-y-3">
              <div className="text-[10px] uppercase tracking-[0.3em] text-white/40">
                边长调节
              </div>
              <SideSlider
                label="a"
                sublabel="直角边 · base"
                value={a}
                onChange={setA}
                accent="#fbbf24"
                onReset={() => setA(3)}
              />
              <SideSlider
                label="b"
                sublabel="直角边 · height"
                value={b}
                onChange={setB}
                accent="#2dd4bf"
                onReset={() => setB(4)}
              />
            </div>

            <FormulaPanel />
            <AreaCompare />
          </div>
        </div>

        <footer className="mt-16 text-center text-[10px] uppercase tracking-[0.3em] text-white/25">
          Geometry is the art of correct reasoning from incorrectly drawn figures.
        </footer>
      </main>
    </div>
  );
}
