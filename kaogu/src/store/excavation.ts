import { create } from 'zustand';
import { STRAT_LAYERS, Artifact } from '@/data/strata';

interface ExcavationState {
  currentIndex: number;
  revealedLayers: string[];
  isAutoPlaying: boolean;
  isDigging: boolean;
  selectedArtifact: Artifact | null;

  startDigging: () => void;
  nextLayer: () => void;
  jumpToLayer: (index: number) => void;
  reset: () => void;
  setAutoPlaying: (v: boolean) => void;
  setDigging: (v: boolean) => void;
  selectArtifact: (a: Artifact | null) => void;
}

export const useExcavationStore = create<ExcavationState>((set, get) => ({
  currentIndex: -1,
  revealedLayers: [],
  isAutoPlaying: false,
  isDigging: false,
  selectedArtifact: null,

  startDigging: () => {
    if (get().currentIndex >= 0) return;
    set({ currentIndex: 0, isDigging: true, revealedLayers: [] });
  },

  nextLayer: () => {
    const { currentIndex } = get();
    if (currentIndex < 0) {
      set({ currentIndex: 0, isDigging: true });
      return;
    }
    if (currentIndex >= STRAT_LAYERS.length - 1) return;
    const next = currentIndex + 1;
    const currentId = STRAT_LAYERS[currentIndex].id;
    set((s) => ({
      currentIndex: next,
      isDigging: true,
      revealedLayers: s.revealedLayers.includes(currentId)
        ? s.revealedLayers
        : [...s.revealedLayers, currentId],
    }));
  },

  jumpToLayer: (index: number) => {
    if (index < 0 || index >= STRAT_LAYERS.length) return;
    const revealedIds = STRAT_LAYERS.slice(0, index).map((l) => l.id);
    set({ currentIndex: index, isDigging: true, revealedLayers: revealedIds });
  },

  reset: () => {
    set({
      currentIndex: -1,
      revealedLayers: [],
      isAutoPlaying: false,
      isDigging: false,
      selectedArtifact: null,
    });
  },

  setAutoPlaying: (v) => set({ isAutoPlaying: v }),
  setDigging: (v) => set({ isDigging: v }),
  selectArtifact: (a) => set({ selectedArtifact: a }),
}));
