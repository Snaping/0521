import { useMemo, useRef, useEffect } from "react";
import * as THREE from "three";
import {
  COLS,
  OUTER_RADIUS_X,
  OUTER_RADIUS_Z,
  INNER_RADIUS_X,
  INNER_RADIUS_Z,
  ARCH_HEIGHT,
  ARCH_WIDTH,
  ARCH_DEPTH,
  LAYER_Y,
  ellipsePoint,
  ellipseTangent,
  PART_COLORS,
} from "./constants";
import { useArchGeometry, useEllipseRingGeometry } from "./geometry";

interface Props {
  visible: boolean;
  selected: boolean;
  onSelect: () => void;
}

function useArchInstances() {
  return useMemo(() => {
    const dummy = new THREE.Object3D();
    const matrices: THREE.Matrix4[] = [];
    const offsets = [
      { y: LAYER_Y.lowerArchBottom, scale: 1.05 },
      { y: LAYER_Y.middleArchBottom, scale: 0.98 },
      { y: LAYER_Y.upperArchBottom, scale: 0.92 },
    ];
    for (const layer of offsets) {
      for (let i = 0; i < COLS; i++) {
        const a = (i / COLS) * Math.PI * 2 + Math.PI / COLS;
        const [x, z] = ellipsePoint(
          a,
          OUTER_RADIUS_X - ARCH_DEPTH / 2,
          OUTER_RADIUS_Z - ARCH_DEPTH / 2,
        );
        const [tx, tz] = ellipseTangent(a, OUTER_RADIUS_X, OUTER_RADIUS_Z);
        const angle = Math.atan2(tz, tx);
        dummy.position.set(x, layer.y + ARCH_HEIGHT / 2, z);
        dummy.rotation.set(0, -angle, 0);
        dummy.scale.set(layer.scale, layer.scale, 1);
        dummy.updateMatrix();
        matrices.push(dummy.matrix.clone());
      }
    }
    return matrices;
  }, []);
}

function useColumnInstances() {
  return useMemo(() => {
    const dummy = new THREE.Object3D();
    const mats: THREE.Matrix4[] = [];
    const offsets = [
      { y: LAYER_Y.lowerArchBottom, height: 2.0 },
      { y: LAYER_Y.middleArchBottom, height: 1.95 },
      { y: LAYER_Y.upperArchBottom, height: 1.9 },
    ];
    for (const layer of offsets) {
      for (let i = 0; i < COLS; i++) {
        const a = (i / COLS) * Math.PI * 2;
        const [x, z] = ellipsePoint(
          a,
          OUTER_RADIUS_X - ARCH_DEPTH / 2,
          OUTER_RADIUS_Z - ARCH_DEPTH / 2,
        );
        dummy.position.set(x, layer.y + layer.height / 2, z);
        dummy.rotation.set(0, 0, 0);
        dummy.scale.set(1, 1, 1);
        dummy.updateMatrix();
        mats.push(dummy.matrix.clone());
      }
    }
    return mats;
  }, []);
}

function InstancedGroup({
  geometry,
  color,
  emissive,
  matrices,
  castShadow = true,
}: {
  geometry: THREE.BufferGeometry;
  color: string;
  emissive: string;
  matrices: THREE.Matrix4[];
  castShadow?: boolean;
}) {
  const ref = useRef<THREE.InstancedMesh>(null);
  useEffect(() => {
    if (!ref.current) return;
    matrices.forEach((m, i) => ref.current!.setMatrixAt(i, m));
    ref.current.instanceMatrix.needsUpdate = true;
  }, [matrices]);
  return (
    <instancedMesh
      ref={ref}
      args={[geometry, undefined as any, matrices.length]}
      castShadow={castShadow}
      receiveShadow={castShadow}
    >
      <meshStandardMaterial
        color={color}
        roughness={0.82}
        metalness={0.05}
        emissive={emissive}
        emissiveIntensity={emissive === "#000000" ? 0 : 0.4}
      />
    </instancedMesh>
  );
}

export default function ArchesLayer({ visible, selected, onSelect }: Props) {
  const archGeom = useArchGeometry({
    width: ARCH_WIDTH,
    height: ARCH_HEIGHT,
    depth: ARCH_DEPTH,
    thickness: 0.18,
    segments: 12,
  });

  const archInstances = useArchInstances();

  const columnGeom = useMemo(
    () => new THREE.CylinderGeometry(0.13, 0.14, 2.0, 12),
    [],
  );
  const columnInstances = useColumnInstances();

  const baseRing = useEllipseRingGeometry({
    innerRadiusX: INNER_RADIUS_X,
    innerRadiusZ: INNER_RADIUS_Z,
    outerRadiusX: OUTER_RADIUS_X,
    outerRadiusZ: OUTER_RADIUS_Z,
    yBottom: 0,
    yTop: LAYER_Y.lowerArchBottom,
    segments: 64,
  });

  const atticRing = useEllipseRingGeometry({
    innerRadiusX: INNER_RADIUS_X - 0.4,
    innerRadiusZ: INNER_RADIUS_Z - 0.4,
    outerRadiusX: OUTER_RADIUS_X - 0.1,
    outerRadiusZ: OUTER_RADIUS_Z - 0.1,
    yBottom: LAYER_Y.atticBottom,
    yTop: LAYER_Y.atticTop,
    segments: 64,
  });

  if (!visible) return null;

  const emissive = selected ? "#553311" : "#000000";

  return (
    <group
      onClick={(e) => {
        e.stopPropagation();
        onSelect();
      }}
    >
      <mesh geometry={baseRing} castShadow receiveShadow>
        <meshStandardMaterial
          color={PART_COLORS.columns}
          roughness={0.85}
          metalness={0.05}
          emissive={selected ? "#553311" : "#000000"}
          emissiveIntensity={selected ? 0.35 : 0}
        />
      </mesh>

      <InstancedGroup
        geometry={archGeom}
        color={PART_COLORS.arches as string}
        emissive={emissive}
        matrices={archInstances}
      />

      <InstancedGroup
        geometry={columnGeom}
        color={PART_COLORS.columns as string}
        emissive={emissive}
        matrices={columnInstances}
      />

      <mesh geometry={atticRing} castShadow receiveShadow>
        <meshStandardMaterial
          color={PART_COLORS.attic}
          roughness={0.9}
          metalness={0.02}
          emissive={selected ? "#332211" : "#000000"}
          emissiveIntensity={selected ? 0.35 : 0}
        />
      </mesh>
    </group>
  );
}
