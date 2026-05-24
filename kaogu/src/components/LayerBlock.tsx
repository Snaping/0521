import { motion, AnimatePresence } from 'framer-motion';
import { StratLayer, Artifact } from '@/data/strata';
import { useExcavationStore } from '@/store/excavation';

interface Props {
  layer: StratLayer;
  index: number;
}

export function LayerBlock({ layer, index }: Props) {
  const currentIndex = useExcavationStore((s) => s.currentIndex);
  const revealedLayers = useExcavationStore((s) => s.revealedLayers);
  const isDigging = useExcavationStore((s) => s.isDigging);
  const selectArtifact = useExcavationStore((s) => s.selectArtifact);

  const isActive = currentIndex === index;
  const isRevealed = revealedLayers.includes(layer.id);
  const isVisible = isActive || isRevealed;

  return (
    <div
      className="relative w-full border-b border-black/40 overflow-hidden"
      style={{
        height: 'clamp(140px, 18vh, 220px)',
        background: `linear-gradient(180deg, ${layer.eraColor} 0%, ${layer.eraColorSoft} 100%)`,
      }}
    >
      <div className="absolute inset-0 soil-texture opacity-70" />
      <div className="absolute inset-0 soil-crack opacity-40" />

      <div className="absolute left-4 top-3 z-20 flex items-center gap-3">
        <div className="flex items-center justify-center w-9 h-9 rounded-full border border-earth-300/70 bg-black/40 text-earth-100 text-sm font-serif">
          {index + 1}
        </div>
        <div>
          <div className="layer-title text-earth-100 text-base md:text-lg font-semibold tracking-wider">
            {layer.name}
          </div>
          <div className="text-[11px] md:text-xs text-earth-200/70 tracking-wide">
            {layer.era} · 深度 {layer.depth[0]}–{layer.depth[1]} m
          </div>
        </div>
      </div>

      <AnimatePresence>
        {isVisible && (
          <motion.div
            key={layer.id}
            initial={{ opacity: 0, y: 20 }}
            animate={{ opacity: 1, y: 0 }}
            exit={{ opacity: 0 }}
            transition={{ duration: 0.6, ease: 'easeOut' }}
            className="absolute inset-0 flex items-center justify-center gap-4 md:gap-6 px-20 pt-10 pb-4"
          >
            {layer.artifacts.map((a, i) => (
              <ArtifactCard key={a.id} artifact={a} delay={i * 0.15} onClick={() => selectArtifact(a)} />
            ))}
          </motion.div>
        )}
      </AnimatePresence>

      {isActive && isDigging && (
        <>
          <motion.div
            className="absolute left-10 top-1/2 -translate-y-1/2 text-5xl z-30 pointer-events-none"
            animate={{ rotate: [-8, 8, -8], x: [0, -4, 4] }}
            transition={{ duration: 0.4, repeat: 3 }}
          >
            ⛏️
          </motion.div>
          {[...Array(8)].map((_, i) => (
            <motion.span
              key={i}
              className="absolute bottom-4 rounded-full bg-earth-300/50 z-20 pointer-events-none"
              style={{
                width: 6 + Math.random() * 10,
                height: 6 + Math.random() * 10,
                left: `${15 + i * 9}%`,
              }}
              initial={{ opacity: 0, y: 0, scale: 0.6 }}
              animate={{ opacity: [0, 0.9, 0], y: -30 - Math.random() * 40, scale: 1.6 }}
              transition={{ duration: 1.1, delay: i * 0.08, ease: 'easeOut' }}
            />
          ))}
        </>
      )}

      {!isVisible && (
        <div className="absolute inset-0 bg-black/30 flex items-center justify-center z-10">
          <div className="layer-title text-earth-200/50 text-sm tracking-[0.4em]">
            尚未发掘
          </div>
        </div>
      )}
    </div>
  );
}

function ArtifactCard({
  artifact,
  delay,
  onClick,
}: {
  artifact: Artifact;
  delay: number;
  onClick: () => void;
}) {
  return (
    <motion.button
      initial={{ opacity: 0, y: 30, scale: 0.6, rotate: -8 }}
      animate={{ opacity: 1, y: 0, scale: 1, rotate: 0 }}
      transition={{ duration: 0.7, delay, ease: 'easeOut' }}
      whileHover={{ y: -6, scale: 1.06 }}
      whileTap={{ scale: 0.96 }}
      onClick={onClick}
      className="artifact-ring relative flex flex-col items-center justify-end rounded-lg px-4 py-3 w-24 md:w-28"
      style={{ background: `linear-gradient(180deg, ${artifact.color}55 0%, #1e1612cc 100%)` }}
    >
      <div className="text-3xl md:text-4xl mb-1 drop-shadow-lg">{artifact.emoji}</div>
      <div className="text-[10px] md:text-xs text-earth-100 font-serif text-center leading-tight">
        {artifact.name}
      </div>
      <div className="mt-0.5 text-[9px] text-earth-200/70 tracking-wide">{artifact.period}</div>
      <div className="absolute -top-1 -right-1 w-2.5 h-2.5 rounded-full bg-earth-300 animate-shimmer" />
    </motion.button>
  );
}
