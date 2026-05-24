import { useSceneStore, PART_INFO } from "@/store/scene";
import ArchesLayer from "./ArchesLayer";
import SeatingTier from "./SeatingTier";
import Hypogeum from "./Hypogeum";

export default function ColosseumModel() {
  const layers = useSceneStore((s) => s.layers);
  const selectedPart = useSceneStore((s) => s.selectedPart);
  const setSelectedPart = useSceneStore((s) => s.setSelectedPart);

  const isSelected = (key: string) => selectedPart === key;

  const handleSelect = (key: string) => {
    setSelectedPart(selectedPart === key ? null : key);
  };

  return (
    <group position={[0, 0, 0]} onPointerMissed={() => setSelectedPart(null)}>
      <ArchesLayer
        visible={layers.arches || layers.columns}
        selected={isSelected("arches") || isSelected("columns")}
        onSelect={() => handleSelect("arches")}
      />
      <SeatingTier
        visible={layers.seats}
        selected={isSelected("seats")}
        onSelect={() => handleSelect("seats")}
      />
      <Hypogeum
        visible={layers.hypogeum}
        selected={isSelected("hypogeum")}
        onSelect={() => handleSelect("hypogeum")}
      />
      <ArenaFloor
        visible={layers.arena}
        selected={isSelected("arena")}
        onSelect={() => handleSelect("arena")}
      />
    </group>
  );
}

function ArenaFloor({
  visible,
  selected,
  onSelect,
}: {
  visible: boolean;
  selected: boolean;
  onSelect: () => void;
}) {
  if (!visible) return null;
  return (
    <mesh
      position={[0, 0.002, 0]}
      rotation={[-Math.PI / 2, 0, 0]}
      scale={[4.7, 3.4, 1]}
      onClick={(e) => {
        e.stopPropagation();
        onSelect();
      }}
    >
      <ringGeometry args={[0.01, 1, 64]} />
      <meshStandardMaterial
        color={selected ? "#d89848" : "#8c6a3f"}
        roughness={0.95}
        metalness={0}
        transparent
        opacity={0}
      />
    </mesh>
  );
}
