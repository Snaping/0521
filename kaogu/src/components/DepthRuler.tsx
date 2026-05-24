import { STRAT_LAYERS } from '@/data/strata';
import { useExcavationStore } from '@/store/excavation';

export function DepthRuler() {
  const currentIndex = useExcavationStore((s) => s.currentIndex);
  const jumpToLayer = useExcavationStore((s) => s.jumpToLayer);
  const revealedLayers = useExcavationStore((s) => s.revealedLayers);

  const maxDepth = STRAT_LAYERS[STRAT_LAYERS.length - 1].depth[1];
  const ticks: number[] = [];
  for (let d = 0; d <= maxDepth; d += 1) ticks.push(d);

  const currentDepth =
    currentIndex < 0 ? 0 : STRAT_LAYERS[currentIndex].depth[1];

  return (
    <div className="relative flex flex-col h-full select-none">
      <div className="text-earth-300 text-xs tracking-[0.3em] mb-3 text-center">
        深度 · DEPTH
      </div>
      <div className="relative flex-1 flex">
        <div className="relative w-14 border-r border-earth-500/40">
          {ticks.map((d) => {
            const top = (d / maxDepth) * 100;
            return (
              <div
                key={d}
                className="absolute left-0 w-3 h-px bg-earth-400/70"
                style={{ top: `${top}%` }}
              >
                <span className="absolute left-4 -translate-y-1/2 text-[10px] text-earth-200/70">
                  {d}m
                </span>
              </div>
            );
          })}
        </div>

        <div className="relative flex-1 ml-2">
          {STRAT_LAYERS.map((layer, i) => {
            const top = (layer.depth[0] / maxDepth) * 100;
            const height =
              ((layer.depth[1] - layer.depth[0]) / maxDepth) * 100;
            const isActive = i === currentIndex;
            const isRevealed = revealedLayers.includes(layer.id) || i <= currentIndex && currentIndex >= 0;
            return (
              <button
                key={layer.id}
                onClick={() => jumpToLayer(i)}
                className={`absolute left-0 right-0 rounded-l-md border-l-4 text-left px-2 py-1 text-[11px] transition-all ${
                  isActive
                    ? 'border-earth-300 bg-earth-300/10 text-earth-100 shadow-glow-gold'
                    : isRevealed
                    ? 'border-earth-500/70 bg-earth-800/40 text-earth-200 hover:bg-earth-700/50'
                    : 'border-earth-700/40 bg-earth-900/40 text-earth-400/60 hover:text-earth-200'
                }`}
                style={{
                  top: `${top}%`,
                  height: `calc(${height}% - 4px)`,
                  background: isActive
                    ? `linear-gradient(90deg, ${layer.eraColor}44 0%, transparent 100%)`
                    : undefined,
                }}
              >
                <div className="font-serif text-xs leading-tight">
                  {layer.era}
                </div>
                <div className="text-[10px] opacity-80">{layer.depth[0]}–{layer.depth[1]}m</div>
              </button>
            );
          })}

          <div
            className="absolute left-0 right-0 flex items-center pointer-events-none transition-all duration-700"
            style={{ top: `calc(${(currentDepth / maxDepth) * 100}% - 12px)` }}
          >
            <div className="w-full h-px bg-earth-300/90 shadow-[0_0_12px_rgba(212,165,102,0.8)]" />
            <div className="absolute right-0 translate-x-1 w-3 h-3 rotate-45 bg-earth-300" />
          </div>
        </div>
      </div>
    </div>
  );
}
