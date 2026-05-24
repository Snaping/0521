import { STRAT_LAYERS } from '@/data/strata';
import { useExcavationStore } from '@/store/excavation';

export function Timeline() {
  const currentIndex = useExcavationStore((s) => s.currentIndex);
  const jumpToLayer = useExcavationStore((s) => s.jumpToLayer);

  return (
    <div className="w-full">
      <div className="text-earth-300 text-[10px] tracking-[0.4em] mb-2">
        年代时间轴 · CHRONOLOGY
      </div>
      <div className="relative flex items-center justify-between h-10">
        <div className="absolute left-0 right-0 top-1/2 -translate-y-1/2 h-px bg-earth-500/40" />
        {STRAT_LAYERS.map((layer, i) => {
          const active = i === currentIndex;
          const reached = currentIndex >= 0 && i <= currentIndex;
          return (
            <button
              key={layer.id}
              onClick={() => jumpToLayer(i)}
              className="group relative flex flex-col items-center z-10"
            >
              <div
                className={`w-3 h-3 rounded-full border-2 transition-all ${
                  active
                    ? 'bg-earth-300 border-earth-300 scale-150 shadow-glow-gold'
                    : reached
                    ? 'bg-earth-500 border-earth-300'
                    : 'bg-transparent border-earth-600 group-hover:border-earth-400'
                }`}
              />
              <div
                className={`mt-2 text-[10px] whitespace-nowrap transition-colors ${
                  active ? 'text-earth-100 font-semibold' : 'text-earth-400/70 group-hover:text-earth-200'
                }`}
              >
                {layer.era}
              </div>
            </button>
          );
        })}
      </div>
    </div>
  );
}
