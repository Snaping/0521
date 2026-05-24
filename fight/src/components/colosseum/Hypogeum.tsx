import { useMemo } from "react";
import * as THREE from "three";
import {
  ARENA_RADIUS_X,
  ARENA_RADIUS_Z,
  LAYER_Y,
  PART_COLORS,
  COLS,
} from "./constants";

interface Props {
  visible: boolean;
  selected: boolean;
  onSelect: () => void;
}

export default function Hypogeum({ visible, selected, onSelect }: Props) {
  const floorGeom = useMemo(() => {
    const shape = new THREE.Shape();
    const segments = 64;
    for (let i = 0; i <= segments; i++) {
      const a = (i / segments) * Math.PI * 2;
      const x = Math.cos(a) * (ARENA_RADIUS_X + 0.15);
      const z = Math.sin(a) * (ARENA_RADIUS_Z + 0.15);
      if (i === 0) shape.moveTo(x, z);
      else shape.lineTo(x, z);
    }
    const geom = new THREE.ExtrudeGeometry(shape, {
      depth: 0.1,
      bevelEnabled: false,
      curveSegments: 2,
    });
    geom.rotateX(-Math.PI / 2);
    geom.translate(0, LAYER_Y.hypogeumTop, 0);
    return geom;
  }, []);

  const outerWallGeom = useMemo(() => {
    const inner = new THREE.Shape();
    const outer = new THREE.Path();
    const segments = 64;
    for (let i = 0; i <= segments; i++) {
      const a = (i / segments) * Math.PI * 2;
      const x = Math.cos(a) * ARENA_RADIUS_X;
      const z = Math.sin(a) * ARENA_RADIUS_Z;
      if (i === 0) inner.moveTo(x, z);
      else inner.lineTo(x, z);
    }
    for (let i = 0; i <= segments; i++) {
      const a = (i / segments) * Math.PI * 2;
      const x = Math.cos(a) * (ARENA_RADIUS_X + 0.3);
      const z = Math.sin(a) * (ARENA_RADIUS_Z + 0.3);
      if (i === 0) outer.moveTo(x, z);
      else outer.lineTo(x, z);
    }
    inner.holes.push(outer);
    const geom = new THREE.ExtrudeGeometry(inner, {
      depth: 1.2,
      bevelEnabled: false,
      curveSegments: 2,
    });
    geom.rotateX(-Math.PI / 2);
    geom.translate(0, LAYER_Y.hypogeumTop - 1.2, 0);
    return geom;
  }, []);

  const centralAxis = useMemo(
    () => new THREE.BoxGeometry(0.4, 1.1, ARENA_RADIUS_Z * 2 - 0.4),
    [],
  );

  const crossWalls = useMemo(() => {
    const group = new THREE.Group();
    const count = 7;
    for (let i = -count; i <= count; i++) {
      const x = (i / count) * (ARENA_RADIUS_X - 0.6);
      const wall = new THREE.Mesh(
        new THREE.BoxGeometry(0.15, 1.0, ARENA_RADIUS_Z * 2 - 0.5),
      );
      wall.position.set(x, LAYER_Y.hypogeumTop - 0.55, 0);
      group.add(wall);
    }
    return group;
  }, []);

  const elevatorShafts = useMemo(() => {
    const geoms: THREE.BufferGeometry[] = [];
    const count = 16;
    const rX = ARENA_RADIUS_X - 1.0;
    const rZ = ARENA_RADIUS_Z - 0.7;
    for (let i = 0; i < count; i++) {
      const a = (i / count) * Math.PI * 2;
      const x = Math.cos(a) * rX;
      const z = Math.sin(a) * rZ;
      const shaft = new THREE.BoxGeometry(0.7, 0.9, 0.7);
      shaft.translate(x, LAYER_Y.hypogeumTop - 0.45, z);
      geoms.push(shaft);
    }
    const merged = mergeGeoms(geoms);
    return merged;
  }, []);

  const tunnels = useMemo(() => {
    const geoms: THREE.BufferGeometry[] = [];
    const count = 4;
    for (let i = 0; i < count; i++) {
      const a = (i / count) * Math.PI * 2 + Math.PI / 4;
      const x = Math.cos(a);
      const z = Math.sin(a);
      const tunnel = new THREE.BoxGeometry(
        1.6,
        1.0,
        ARENA_RADIUS_X + 1.0,
      );
      tunnel.translate(
        (x * (ARENA_RADIUS_X + 0.5)) / 2,
        LAYER_Y.hypogeumTop - 0.55,
        (z * (ARENA_RADIUS_Z + 0.5)) / 2,
      );
      tunnel.rotateY(-a + Math.PI / 2);
      geoms.push(tunnel);
    }
    return mergeGeoms(geoms);
  }, []);

  if (!visible) return null;

  const emissive = selected ? "#2a1505" : "#000000";
  const emissiveIntensity = selected ? 0.4 : 0;

  return (
    <group
      onClick={(e) => {
        e.stopPropagation();
        onSelect();
      }}
    >
      <mesh geometry={floorGeom} receiveShadow>
        <meshStandardMaterial
          color={PART_COLORS.hypogeumWall}
          roughness={0.9}
          metalness={0}
        />
      </mesh>

      <mesh geometry={outerWallGeom} castShadow receiveShadow>
        <meshStandardMaterial
          color={PART_COLORS.hypogeumWall}
          roughness={0.95}
          metalness={0.02}
          emissive={emissive}
          emissiveIntensity={emissiveIntensity}
        />
      </mesh>

      <mesh
        geometry={centralAxis}
        position={[0, LAYER_Y.hypogeumTop - 0.55, 0]}
        castShadow
        receiveShadow
      >
        <meshStandardMaterial
          color={PART_COLORS.hypogeum}
          roughness={0.92}
          metalness={0.02}
          emissive={emissive}
          emissiveIntensity={emissiveIntensity}
        />
      </mesh>

      <primitive object={crossWalls}>
        <meshStandardMaterial
          color={PART_COLORS.hypogeum}
          roughness={0.92}
          metalness={0.02}
          emissive={emissive}
          emissiveIntensity={emissiveIntensity}
        />
      </primitive>

      <mesh geometry={elevatorShafts} castShadow>
        <meshStandardMaterial
          color={PART_COLORS.arena}
          roughness={0.85}
          metalness={0.1}
          emissive={selected ? "#553311" : "#000000"}
          emissiveIntensity={selected ? 0.6 : 0}
        />
      </mesh>

      <mesh geometry={tunnels} castShadow>
        <meshStandardMaterial
          color={PART_COLORS.hypogeum}
          roughness={0.9}
          metalness={0.02}
          emissive={emissive}
          emissiveIntensity={emissiveIntensity}
        />
      </mesh>

      {Array.from({ length: COLS }).map((_, i) => {
        const a = (i / COLS) * Math.PI * 2;
        const x = Math.cos(a) * (ARENA_RADIUS_X - 0.5);
        const z = Math.sin(a) * (ARENA_RADIUS_Z - 0.5);
        return (
          <pointLight
            key={i}
            position={[x, LAYER_Y.hypogeumTop - 0.3, z]}
            color="#ff8844"
            intensity={0.4}
            distance={2.2}
            decay={2}
          />
        );
      })}
    </group>
  );
}

function mergeGeoms(geometries: THREE.BufferGeometry[]) {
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
