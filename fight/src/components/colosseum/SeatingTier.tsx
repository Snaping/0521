import { useMemo } from "react";
import * as THREE from "three";
import {
  INNER_RADIUS_X,
  INNER_RADIUS_Z,
  ARENA_RADIUS_X,
  ARENA_RADIUS_Z,
  LAYER_Y,
  PART_COLORS,
} from "./constants";
import { useEllipseRingGeometry } from "./geometry";

interface TierDef {
  color: string;
  key: string;
  innerX: number;
  innerZ: number;
  outerX: number;
  outerZ: number;
  yBottom: number;
  yTop: number;
  label: string;
}

const TIERS: TierDef[] = [
  {
    key: "senator",
    color: PART_COLORS.seats_senator as string,
    innerX: ARENA_RADIUS_X + 0.1,
    innerZ: ARENA_RADIUS_Z + 0.1,
    outerX: INNER_RADIUS_X - 0.55,
    outerZ: INNER_RADIUS_Z - 0.4,
    yBottom: 0.08,
    yTop: 0.55,
    label: "Ima Cavea · 元老院席",
  },
  {
    key: "equite",
    color: PART_COLORS.seats_equite as string,
    innerX: ARENA_RADIUS_X + 0.1,
    innerZ: ARENA_RADIUS_Z + 0.1,
    outerX: INNER_RADIUS_X - 0.25,
    outerZ: INNER_RADIUS_Z - 0.2,
    yBottom: 0.55,
    yTop: 1.1,
    label: "Media Cavea · 骑士席",
  },
  {
    key: "plebs",
    color: PART_COLORS.seats_plebs as string,
    innerX: ARENA_RADIUS_X + 0.1,
    innerZ: ARENA_RADIUS_Z + 0.1,
    outerX: INNER_RADIUS_X + 0.05,
    outerZ: INNER_RADIUS_Z,
    yBottom: 1.1,
    yTop: 1.75,
    label: "Summa Cavea · 平民席",
  },
  {
    key: "matricidae",
    color: PART_COLORS.seats_matricidae as string,
    innerX: ARENA_RADIUS_X + 0.1,
    innerZ: ARENA_RADIUS_Z + 0.1,
    outerX: INNER_RADIUS_X + 0.35,
    outerZ: INNER_RADIUS_Z + 0.2,
    yBottom: 1.75,
    yTop: 2.35,
    label: "Summum · 妇孺席",
  },
];

interface Props {
  visible: boolean;
  selected: boolean;
  onSelect: () => void;
}

export default function SeatingTier({ visible, selected, onSelect }: Props) {
  const arenaFloor = useEllipseRingGeometry({
    innerRadiusX: 0.01,
    innerRadiusZ: 0.01,
    outerRadiusX: ARENA_RADIUS_X,
    outerRadiusZ: ARENA_RADIUS_Z,
    yBottom: -0.05,
    yTop: 0.05,
    segments: 48,
  });

  if (!visible) return null;

  return (
    <group
      onClick={(e) => {
        e.stopPropagation();
        onSelect();
      }}
    >
      <mesh geometry={arenaFloor} receiveShadow>
        <meshStandardMaterial
          color={PART_COLORS.arena}
          roughness={0.95}
          metalness={0}
        />
      </mesh>

      {TIERS.map((tier) => (
        <SeatRing key={tier.key} tier={tier} selected={selected} />
      ))}

      <PodiumWall selected={selected} />
    </group>
  );
}

function SeatRing({ tier, selected }: { tier: TierDef; selected: boolean }) {
  const geom = useEllipseRingGeometry({
    innerRadiusX: tier.innerX,
    innerRadiusZ: tier.innerZ,
    outerRadiusX: tier.outerX,
    outerRadiusZ: tier.outerZ,
    yBottom: tier.yBottom,
    yTop: tier.yTop,
    segments: 48,
  });

  const stepsGeom = useMemo(() => {
    const group = new THREE.BufferGeometry();
    const height = tier.yTop - tier.yBottom;
    const stepH = height / 6;
    const geoms: THREE.BufferGeometry[] = [];
    for (let i = 0; i < 6; i++) {
      const frac = i / 6;
      const ox = THREE.MathUtils.lerp(tier.innerX, tier.outerX, frac + 0.05);
      const oz = THREE.MathUtils.lerp(tier.innerZ, tier.outerZ, frac + 0.05);
      const ix = THREE.MathUtils.lerp(tier.innerX, tier.outerX, frac + 0.15);
      const iz = THREE.MathUtils.lerp(tier.innerZ, tier.outerZ, frac + 0.15);
      const step = makeEllipseRing(ox, oz, ix, iz, 0.06, 48);
      step.translate(0, tier.yBottom + i * stepH, 0);
      geoms.push(step);
    }
    const merged = mergeGeometries(geoms);
    return merged;
  }, [tier]);

  return (
    <group>
      <mesh geometry={geom} castShadow receiveShadow>
        <meshStandardMaterial
          color={tier.color}
          roughness={0.88}
          metalness={0.02}
          emissive={selected ? "#2a1505" : "#000000"}
          emissiveIntensity={selected ? 0.4 : 0}
        />
      </mesh>
      <mesh geometry={stepsGeom} castShadow>
        <meshStandardMaterial
          color={"#000000"}
          roughness={1}
          metalness={0}
          transparent
          opacity={0}
        />
      </mesh>
    </group>
  );
}

function PodiumWall({ selected }: { selected: boolean }) {
  const geom = useEllipseRingGeometry({
    innerRadiusX: ARENA_RADIUS_X,
    innerRadiusZ: ARENA_RADIUS_Z,
    outerRadiusX: ARENA_RADIUS_X + 0.12,
    outerRadiusZ: ARENA_RADIUS_Z + 0.12,
    yBottom: 0.05,
    yTop: 0.5,
    segments: 48,
  });
  return (
    <mesh geometry={geom} castShadow receiveShadow>
      <meshStandardMaterial
        color={PART_COLORS.columns}
        roughness={0.85}
        metalness={0.05}
        emissive={selected ? "#2a1505" : "#000000"}
        emissiveIntensity={selected ? 0.4 : 0}
      />
    </mesh>
  );
}

function makeEllipseRing(
  outerX: number,
  outerZ: number,
  innerX: number,
  innerZ: number,
  depth: number,
  segments = 48,
) {
  const shape = new THREE.Shape();
  const hole = new THREE.Path();
  for (let i = 0; i <= segments; i++) {
    const a = (i / segments) * Math.PI * 2;
    const x = Math.cos(a) * outerX;
    const z = Math.sin(a) * outerZ;
    if (i === 0) shape.moveTo(x, z);
    else shape.lineTo(x, z);
  }
  for (let i = 0; i <= segments; i++) {
    const a = (i / segments) * Math.PI * 2;
    const x = Math.cos(a) * innerX;
    const z = Math.sin(a) * innerZ;
    if (i === 0) hole.moveTo(x, z);
    else hole.lineTo(x, z);
  }
  shape.holes.push(hole);
  const geom = new THREE.ExtrudeGeometry(shape, {
    depth,
    bevelEnabled: false,
    curveSegments: 2,
  });
  geom.rotateX(-Math.PI / 2);
  return geom;
}

function mergeGeometries(geometries: THREE.BufferGeometry[]) {
  let totalPos = 0;
  let totalIdx = 0;
  for (const g of geometries) {
    const pos = g.getAttribute("position") as THREE.BufferAttribute;
    totalPos += pos.count;
    const idx = g.getIndex();
    totalIdx += idx ? idx.count : pos.count;
  }
  const positions = new Float32Array(totalPos * 3);
  const normals = new Float32Array(totalPos * 3);
  const indices = new Uint32Array(totalIdx);
  let posOffset = 0;
  let idxOffset = 0;
  let idxBase = 0;
  for (const g of geometries) {
    g.computeVertexNormals();
    const p = g.getAttribute("position") as THREE.BufferAttribute;
    const n = g.getAttribute("normal") as THREE.BufferAttribute;
    positions.set(p.array as Float32Array, posOffset * 3);
    normals.set(n.array as Float32Array, posOffset * 3);
    const idx = g.getIndex();
    if (idx) {
      for (let i = 0; i < idx.count; i++) {
        indices[idxOffset + i] = (idx.array as Uint32Array)[i] + idxBase;
      }
      idxOffset += idx.count;
    } else {
      for (let i = 0; i < p.count; i++) {
        indices[idxOffset + i] = i + idxBase;
      }
      idxOffset += p.count;
    }
    posOffset += p.count;
    idxBase += p.count;
  }
  const out = new THREE.BufferGeometry();
  out.setAttribute("position", new THREE.BufferAttribute(positions, 3));
  out.setAttribute("normal", new THREE.BufferAttribute(normals, 3));
  out.setIndex(new THREE.BufferAttribute(indices, 1));
  return out;
}
