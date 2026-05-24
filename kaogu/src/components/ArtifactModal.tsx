import { AnimatePresence, motion } from 'framer-motion';
import { X, Calendar, MapPin, Sparkles, Package } from 'lucide-react';
import { Artifact, STRAT_LAYERS } from '@/data/strata';
import { useExcavationStore } from '@/store/excavation';

export function ArtifactModal() {
  const artifact = useExcavationStore((s) => s.selectedArtifact);
  const selectArtifact = useExcavationStore((s) => s.selectArtifact);

  const related =
    artifact
      ? STRAT_LAYERS.flatMap((l) =>
          l.artifacts.filter((a) => a.id !== artifact.id && a.dynasty === artifact.dynasty).slice(0, 3)
        )
      : [];

  return (
    <AnimatePresence>
      {artifact && (
        <motion.div
          className="fixed inset-0 z-50 flex items-center justify-center p-4"
          initial={{ opacity: 0 }}
          animate={{ opacity: 1 }}
          exit={{ opacity: 0 }}
          onClick={() => selectArtifact(null)}
        >
          <div className="absolute inset-0 bg-black/75 backdrop-blur-sm" />
          <motion.div
            className="relative w-full max-w-3xl rounded-2xl border border-earth-500/40 parchment p-8 shadow-2xl"
            initial={{ scale: 0.85, opacity: 0, y: 20 }}
            animate={{ scale: 1, opacity: 1, y: 0 }}
            exit={{ scale: 0.85, opacity: 0, y: 20 }}
            transition={{ type: 'spring', stiffness: 220, damping: 22 }}
            onClick={(e) => e.stopPropagation()}
          >
            <button
              className="absolute top-4 right-4 text-earth-300 hover:text-earth-100 transition"
              onClick={() => selectArtifact(null)}
              aria-label="关闭"
            >
              <X size={22} />
            </button>

            <div className="flex flex-col md:flex-row gap-8">
              <div
                className="relative flex items-center justify-center rounded-xl border border-earth-500/30 aspect-square md:w-64 shrink-0 overflow-hidden"
                style={{ background: `radial-gradient(circle at 50% 40%, ${artifact.color}66 0%, #1e1612 70%)` }}
              >
                <motion.div
                  initial={{ scale: 0.6, rotate: -12, opacity: 0 }}
                  animate={{ scale: 1, rotate: 0, opacity: 1 }}
                  transition={{ duration: 0.6, ease: 'easeOut' }}
                  className="text-8xl drop-shadow-[0_6px_14px_rgba(0,0,0,0.6)]"
                >
                  {artifact.emoji}
                </motion.div>
                <div className="absolute inset-0 artifact-ring rounded-xl" />
              </div>

              <div className="flex-1 min-w-0">
                <div className="text-earth-300 text-xs tracking-[0.3em] mb-2">
                  {artifact.dynasty}
                </div>
                <h2 className="font-serif text-3xl md:text-4xl text-earth-100 leading-tight">
                  {artifact.name}
                </h2>

                <div className="grid grid-cols-2 gap-x-4 gap-y-2 mt-5 text-sm">
                  <InfoRow icon={<Calendar size={14} />} label="年代" value={artifact.period} />
                  <InfoRow icon={<Package size={14} />} label="材质" value={artifact.material} />
                  <InfoRow icon={<MapPin size={14} />} label="出土" value={artifact.location} />
                  <InfoRow icon={<Sparkles size={14} />} label="时代" value={artifact.dynasty} />
                </div>

                <p className="mt-5 text-earth-200/90 leading-relaxed text-[15px]">
                  {artifact.description}
                </p>

                {related.length > 0 && (
                  <div className="mt-6">
                    <div className="text-earth-300 text-xs tracking-widest mb-2">相关文物</div>
                    <div className="flex gap-2 flex-wrap">
                      {related.map((r) => (
                        <button
                          key={r.id}
                          onClick={() => selectArtifact(r)}
                          className="px-3 py-1.5 rounded-md border border-earth-500/40 text-earth-200 text-sm hover:bg-earth-500/20 hover:border-earth-400 transition flex items-center gap-1.5"
                        >
                          <span>{r.emoji}</span>
                          <span>{r.name}</span>
                        </button>
                      ))}
                    </div>
                  </div>
                )}
              </div>
            </div>
          </motion.div>
        </motion.div>
      )}
    </AnimatePresence>
  );
}

function InfoRow({ icon, label, value }: { icon: React.ReactNode; label: string; value: string }) {
  return (
    <div className="flex items-center gap-2">
      <div className="text-earth-400">{icon}</div>
      <div className="text-earth-400/80 text-xs w-10">{label}</div>
      <div className="text-earth-100 text-sm truncate">{value}</div>
    </div>
  );
}
