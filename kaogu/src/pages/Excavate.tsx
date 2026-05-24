import { useEffect, useRef } from 'react';
import { motion, AnimatePresence } from 'framer-motion';
import { Play, Pause, RotateCcw, ArrowDown, Home, Info } from 'lucide-react';
import { Link } from 'react-router-dom';
import { STRAT_LAYERS } from '@/data/strata';
import { useExcavationStore } from '@/store/excavation';
import { LayerBlock } from '@/components/LayerBlock';
import { DepthRuler } from '@/components/DepthRuler';
import { Timeline } from '@/components/Timeline';
import { ArtifactModal } from '@/components/ArtifactModal';

export default function ExcavatePage() {
  const currentIndex = useExcavationStore((s) => s.currentIndex);
  const isAutoPlaying = useExcavationStore((s) => s.isAutoPlaying);
  const isDigging = useExcavationStore((s) => s.isDigging);
  const startDigging = useExcavationStore((s) => s.startDigging);
  const nextLayer = useExcavationStore((s) => s.nextLayer);
  const reset = useExcavationStore((s) => s.reset);
  const setAutoPlaying = useExcavationStore((s) => s.setAutoPlaying);
  const setDigging = useExcavationStore((s) => s.setDigging);
  const scrollRef = useRef<HTMLDivElement>(null);

  const currentLayer = currentIndex >= 0 ? STRAT_LAYERS[currentIndex] : null;
  const isFinished = currentIndex === STRAT_LAYERS.length - 1 && !isDigging;

  useEffect(() => {
    if (!isAutoPlaying) return;
    if (currentIndex >= STRAT_LAYERS.length - 1) {
      setAutoPlaying(false);
      return;
    }
    const timer = setTimeout(() => {
      nextLayer();
    }, 2800);
    return () => clearTimeout(timer);
  }, [isAutoPlaying, currentIndex, nextLayer, setAutoPlaying]);

  useEffect(() => {
    if (isDigging) {
      const t = setTimeout(() => setDigging(false), 900);
      return () => clearTimeout(t);
    }
  }, [isDigging, currentIndex, setDigging]);

  useEffect(() => {
    if (currentIndex >= 0 && scrollRef.current) {
      const container = scrollRef.current;
      const el = container.querySelector<HTMLElement>(`[data-layer-index="${currentIndex}"]`);
      if (el) {
        container.scrollTo({ top: el.offsetTop - 40, behavior: 'smooth' });
      }
    }
  }, [currentIndex]);

  const toggleAuto = () => setAutoPlaying(!isAutoPlaying);

  return (
    <div className="min-h-screen flex flex-col parchment">
      <header className="flex items-center justify-between px-6 md:px-10 py-4 border-b border-earth-700/40">
        <div className="flex items-center gap-3">
          <Link to="/" className="text-earth-300 hover:text-earth-100 transition">
            <Home size={20} />
          </Link>
          <div>
            <div className="layer-title text-earth-100 text-xl md:text-2xl tracking-[0.3em]">
              层累千年
            </div>
            <div className="text-earth-400/70 text-[11px] tracking-[0.35em]">
              ARCHAEOLOGICAL STRATIGRAPHY EXHIBITION
            </div>
          </div>
        </div>
        <div className="hidden md:block w-96">
          <Timeline />
        </div>
      </header>

      <main className="flex-1 flex gap-4 p-4 md:p-6 overflow-hidden">
        <aside className="hidden lg:flex flex-col w-40 xl:w-52 shrink-0 py-2">
          <DepthRuler />
        </aside>

        <section className="flex-1 flex flex-col min-w-0">
          <div className="mb-3 flex items-end justify-between gap-4">
            <div className="min-w-0">
              <AnimatePresence mode="wait">
                {currentLayer ? (
                  <motion.div
                    key={currentLayer.id}
                    initial={{ opacity: 0, y: 8 }}
                    animate={{ opacity: 1, y: 0 }}
                    exit={{ opacity: 0, y: -8 }}
                    className="flex items-baseline gap-3 flex-wrap"
                  >
                    <div className="layer-title text-earth-100 text-xl md:text-2xl">
                      第 {currentIndex + 1} 层 · {currentLayer.name}
                    </div>
                    <div className="text-earth-300/80 text-sm">
                      {currentLayer.era}
                    </div>
                  </motion.div>
                ) : (
                  <motion.div
                    key="idle"
                    initial={{ opacity: 0 }}
                    animate={{ opacity: 1 }}
                    className="layer-title text-earth-300/80 text-lg"
                  >
                    准备就绪，点击「开始挖掘」开启一段穿越地层的旅程
                  </motion.div>
                )}
              </AnimatePresence>
              {currentLayer && (
                <div className="text-earth-300/70 text-sm mt-1 leading-relaxed">
                  {currentLayer.description}
                </div>
              )}
            </div>
            <div className="hidden sm:flex flex-col items-end text-earth-300/80 text-xs">
              {currentIndex < 0 ? (
                <span>尚未发掘</span>
              ) : (
                <>
                  <span>已发掘 {currentIndex + 1} / {STRAT_LAYERS.length} 层</span>
                  <span className="mt-0.5">
                    当前深度 {currentLayer?.depth[1]} m
                  </span>
                </>
              )}
            </div>
          </div>

          <div
            ref={scrollRef}
            className="relative flex-1 overflow-y-auto scroll-thin rounded-xl border border-earth-700/40 bg-earth-900/40 shadow-inset-soil"
          >
            <div className="absolute top-0 left-0 right-0 h-16 bg-gradient-to-b from-earth-700/60 to-transparent z-10 pointer-events-none">
              <div className="flex items-center justify-center h-full gap-2 text-earth-200/60 text-xs tracking-[0.35em]">
                <span>🌿 地表</span>
                <span className="w-16 h-px bg-earth-500/40" />
                <span>地表植被与人类活动</span>
              </div>
            </div>

            <div className="pt-16">
              {STRAT_LAYERS.map((layer, i) => (
                <div key={layer.id} data-layer-index={i}>
                  <LayerBlock layer={layer} index={i} />
                </div>
              ))}
            </div>
          </div>

          <div className="mt-4 flex flex-wrap items-center gap-3">
            {currentIndex < 0 ? (
              <button className="btn-primary" onClick={startDigging}>
                <ArrowDown size={18} /> 开始挖掘
              </button>
            ) : (
              <>
                <button
                  className="btn-primary"
                  onClick={nextLayer}
                  disabled={isFinished}
                >
                  <ArrowDown size={18} />
                  {isFinished ? '已抵达生土层' : '继续下一层'}
                </button>
                <button className="btn-ghost" onClick={toggleAuto}>
                  {isAutoPlaying ? <Pause size={16} /> : <Play size={16} />}
                  {isAutoPlaying ? '暂停自动' : '自动播放'}
                </button>
                <button className="btn-ghost" onClick={reset}>
                  <RotateCcw size={16} /> 重置
                </button>
                <div className="ml-auto flex items-center gap-2 text-earth-400 text-xs">
                  <Info size={14} />
                  点击文物查看详情 · 点击时间轴/深度标尺快速跳转
                </div>
              </>
            )}
          </div>

          <div className="md:hidden mt-3">
            <Timeline />
          </div>
        </section>
      </main>

      <ArtifactModal />
    </div>
  );
}
