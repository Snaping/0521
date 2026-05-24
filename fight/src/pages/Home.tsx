import ColosseumScene from "@/components/colosseum/ColosseumScene";
import ControlPanel from "@/components/colosseum/ControlPanel";

export default function Home() {
  return (
    <div className="relative w-screen h-screen overflow-hidden bg-[#0c0a08]">
      <div className="absolute inset-0">
        <ColosseumScene />
      </div>
      <div className="absolute inset-0 pointer-events-none">
        <div className="absolute top-0 left-0 right-0 h-24 bg-gradient-to-b from-[#0c0a08] to-transparent" />
        <div className="absolute bottom-0 left-0 right-0 h-24 bg-gradient-to-t from-[#0c0a08] to-transparent" />
      </div>
      <div className="absolute top-4 left-4 z-10 pointer-events-none">
        <h1 className="font-display text-[1.4rem] text-sandstone tracking-[0.25em] drop-shadow-[0_0_20px_rgba(201,164,107,0.35)]">
          COLOSSEVM
        </h1>
        <p className="font-serif text-[0.72rem] text-moonSilver/60 italic tracking-wide mt-1">
          Amphitheatrum Flavium · 公元 72–80
        </p>
      </div>
      <ControlPanel />
    </div>
  );
}
