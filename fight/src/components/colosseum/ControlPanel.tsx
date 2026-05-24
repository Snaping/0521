import { useSceneStore, ViewMode, PART_INFO } from "@/store/scene";
import {
  Eye,
  Building2,
  Users,
  Shovel,
  Ticket,
  Columns3,
  RotateCcw,
  Pause,
  Play,
  Info,
  X,
} from "lucide-react";

const VIEW_OPTIONS: { key: ViewMode; label: string; icon: any }[] = [
  { key: "full", label: "全景", icon: Eye },
  { key: "section", label: "剖面", icon: Building2 },
  { key: "underground", label: "地下", icon: Shovel },
  { key: "closeup", label: "近距", icon: Ticket },
];

const LAYER_OPTIONS = [
  { key: "arches", label: "拱券", Icon: Columns3 },
  { key: "seats", label: "座位", Icon: Users },
  { key: "hypogeum", label: "地下", Icon: Shovel },
  { key: "arena", label: "场地", Icon: Ticket },
] as const;

export default function ControlPanel() {
  const viewMode = useSceneStore((s) => s.viewMode);
  const setViewMode = useSceneStore((s) => s.setViewMode);
  const layers = useSceneStore((s) => s.layers);
  const toggleLayer = useSceneStore((s) => s.toggleLayer);
  const autoRotate = useSceneStore((s) => s.autoRotate);
  const setAutoRotate = useSceneStore((s) => s.setAutoRotate);
  const selectedPart = useSceneStore((s) => s.selectedPart);
  const setSelectedPart = useSceneStore((s) => s.setSelectedPart);

  const info = selectedPart ? PART_INFO[selectedPart] : null;

  return (
    <>
      <div className="absolute top-4 left-1/2 -translate-x-1/2 z-10">
        <div className="glass rounded-full px-3 py-2 flex items-center gap-2">
          <span className="font-display text-[0.72rem] text-sandstone tracking-[0.2em] px-2">
            COLOSSEVM
          </span>
          <div className="w-px h-5 bg-sandstone/30 mx-1" />
          {VIEW_OPTIONS.map((opt) => {
            const Icon = opt.icon;
            return (
              <button
                key={opt.key}
                className={`btn-roman ${viewMode === opt.key ? "active" : ""}`}
                onClick={() => setViewMode(opt.key)}
              >
                <Icon size={13} />
                {opt.label}
              </button>
            );
          })}
          <div className="w-px h-5 bg-sandstone/30 mx-1" />
          <button
            className={`btn-roman ${autoRotate ? "active" : ""}`}
            onClick={() => setAutoRotate(!autoRotate)}
          >
            {autoRotate ? <Pause size={13} /> : <Play size={13} />}
            旋转
          </button>
        </div>
      </div>

      <div className="absolute top-20 left-1/2 -translate-x-1/2 z-10">
        <div className="glass rounded-full px-3 py-2 flex items-center gap-2">
          <span className="font-display text-[0.7rem] text-moonSilver/80 px-2 tracking-widest">
            图层
          </span>
          {LAYER_OPTIONS.map((opt) => {
            const active = (layers as any)[opt.key];
            return (
              <button
                key={opt.key}
                className={`btn-roman ${active ? "active" : ""}`}
                onClick={() => toggleLayer(opt.key as any)}
              >
                <opt.Icon size={13} />
                {opt.label}
              </button>
            );
          })}
        </div>
      </div>

      {info && (
        <div className="absolute bottom-4 right-4 w-[340px] max-w-[90vw] glass rounded-2xl p-5 z-10 scroll-area overflow-y-auto max-h-[70vh]">
          <div className="flex items-start justify-between mb-3">
            <div>
              <h2 className="font-display text-[1.05rem] text-sandstone tracking-widest">
                {info.title}
              </h2>
              {info.latin && (
                <p className="text-[0.72rem] text-moonSilver/60 italic tracking-wide mt-1">
                  {info.latin}
                </p>
              )}
            </div>
            <button
              className="text-moonSilver/60 hover:text-sandstone"
              onClick={() => setSelectedPart(null)}
            >
              <X size={18} />
            </button>
          </div>
          <div className="info-section space-y-4">
            <div>
              <h3>概述</h3>
              <p>{info.summary}</p>
            </div>
            <div>
              <h3>细节</h3>
              <ul className="list-disc pl-4 space-y-1">
                {info.details.map((d, i) => (
                  <li key={i}>{d}</li>
                ))}
              </ul>
            </div>
          </div>
        </div>
      )}

      {!info && (
        <div className="absolute bottom-4 right-4 glass rounded-full px-4 py-2 flex items-center gap-2 z-10">
          <Info size={13} className="text-sandstone" />
          <span className="font-display text-[0.72rem] text-moonSilver/80 tracking-wider">
            点击结构查看信息
          </span>
        </div>
      )}

      <LegendBar />
    </>
  );
}

function LegendBar() {
  const items = [
    { color: "#8c3a2a", label: "Ima Cavea · 元老院" },
    { color: "#a97b3c", label: "Media Cavea · 骑士" },
    { color: "#c4a274", label: "Summa Cavea · 平民" },
    { color: "#d8c79e", label: "Summum · 妇孺" },
  ];
  return (
    <div className="absolute bottom-4 left-4 glass rounded-2xl p-4 z-10">
      <div className="font-display text-[0.7rem] text-sandstone tracking-widest mb-2">
        座位等级
      </div>
      <div className="space-y-1.5">
        {items.map((i) => (
          <div
            key={i.label}
            className="text-[0.75rem] text-moonSilver/80 flex items-center"
          >
            <span
              className="legend-dot"
              style={{ background: i.color, color: i.color }}
            />
            {i.label}
          </div>
        ))}
      </div>
    </div>
  );
}
