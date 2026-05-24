import { Eye, EyeOff, Plus, Trash2 } from "lucide-react";
import { useWaveStore } from "../stores/waveStore";
import type { Wave } from "../utils/waveform";

function Row({ wave }: { wave: Wave }) {
  const updateWave = useWaveStore((s) => s.updateWave);
  const removeWave = useWaveStore((s) => s.removeWave);
  const canRemove = useWaveStore((s) => s.waves.length > 1);

  return (
    <div className="glass rounded-xl p-3">
      <div className="mb-2 flex items-center justify-between">
        <div className="flex items-center gap-2">
          <span
            className="inline-block h-3 w-3 rounded-full shadow-glowcyan"
            style={{ background: wave.color, boxShadow: `0 0 10px ${wave.color}` }}
          />
          <span className="font-mono text-xs text-slate-300">
            f={wave.frequency.toFixed(2)}Hz · A={wave.amplitude.toFixed(2)} · φ={wave.phase.toFixed(2)}
          </span>
        </div>
        <div className="flex items-center gap-1">
          <button
            type="button"
            onClick={() => updateWave(wave.id, { visible: !wave.visible })}
            className="rounded-md p-1.5 text-slate-400 hover:bg-white/5 hover:text-glow-cyan"
            title={wave.visible ? "隐藏" : "显示"}
          >
            {wave.visible ? <Eye size={14} /> : <EyeOff size={14} />}
          </button>
          <button
            type="button"
            onClick={() => removeWave(wave.id)}
            disabled={!canRemove}
            className="rounded-md p-1.5 text-slate-400 hover:bg-red-500/10 hover:text-glow-red disabled:opacity-30"
            title="删除该分波"
          >
            <Trash2 size={14} />
          </button>
        </div>
      </div>

      <div className="space-y-2">
        <LabeledSlider
          label="振幅 A"
          min={0}
          max={3}
          step={0.05}
          value={wave.amplitude}
          onChange={(v) => updateWave(wave.id, { amplitude: v })}
          color={wave.color}
        />
        <LabeledSlider
          label="频率 f"
          min={0.1}
          max={8}
          step={0.05}
          value={wave.frequency}
          onChange={(v) => updateWave(wave.id, { frequency: v })}
          color={wave.color}
        />
        <LabeledSlider
          label="相位 φ"
          min={0}
          max={6.28}
          step={0.05}
          value={wave.phase}
          onChange={(v) => updateWave(wave.id, { phase: v })}
          color={wave.color}
        />
      </div>
    </div>
  );
}

function LabeledSlider({
  label,
  min,
  max,
  step,
  value,
  onChange,
  color,
}: {
  label: string;
  min: number;
  max: number;
  step: number;
  value: number;
  onChange: (v: number) => void;
  color: string;
}) {
  return (
    <div>
      <div className="mb-1 flex items-center justify-between text-[10px] tracking-wider text-slate-400">
        <span>{label}</span>
        <span className="font-mono" style={{ color }}>
          {value.toFixed(2)}
        </span>
      </div>
      <input
        type="range"
        min={min}
        max={max}
        step={step}
        value={value}
        onChange={(e) => onChange(parseFloat(e.target.value))}
        className="seismic-range"
      />
    </div>
  );
}

export default function WaveControls() {
  const waves = useWaveStore((s) => s.waves);
  const addWave = useWaveStore((s) => s.addWave);

  return (
    <div className="space-y-3">
      <div className="flex items-center justify-between">
        <h3 className="font-display text-sm tracking-widest text-slate-200">分波参数</h3>
        <button
          type="button"
          onClick={addWave}
          className="inline-flex items-center gap-1 rounded-full border border-glow-cyan/40 bg-glow-cyan/10 px-3 py-1 text-xs text-glow-cyan hover:bg-glow-cyan/20"
        >
          <Plus size={12} /> 新增分波
        </button>
      </div>
      <div className="space-y-3 max-h-[520px] overflow-y-auto pr-1">
        {waves.map((w) => (
          <Row key={w.id} wave={w} />
        ))}
      </div>
    </div>
  );
}
