import * as THREE from "three";

export const COLS = 40;
export const OUTER_RADIUS_X = 9.5;
export const OUTER_RADIUS_Z = 7.2;
export const INNER_RADIUS_X = 5.6;
export const INNER_RADIUS_Z = 4.2;
export const ARENA_RADIUS_X = 4.8;
export const ARENA_RADIUS_Z = 3.5;

export const ARCH_HEIGHT = 1.75;
export const ARCH_WIDTH = 1.15;
export const ARCH_DEPTH = 0.7;

export const LAYER_Y = {
  hypogeumTop: -1.2,
  arenaFloor: 0,
  seatsBottom: 0.05,
  lowerArchBottom: 0.6,
  lowerArchTop: 2.35,
  middleArchBottom: 2.5,
  middleArchTop: 4.25,
  upperArchBottom: 4.4,
  upperArchTop: 6.15,
  atticBottom: 6.25,
  atticTop: 7.3,
};

export function ellipsePoint(
  angle: number,
  rx: number,
  rz: number,
): [number, number] {
  return [Math.cos(angle) * rx, Math.sin(angle) * rz];
}

export function ellipseTangent(
  angle: number,
  rx: number,
  rz: number,
): [number, number] {
  const tx = -Math.sin(angle) * rx;
  const tz = Math.cos(angle) * rz;
  const len = Math.hypot(tx, tz);
  return [tx / len, tz / len];
}

export const PART_COLORS: Record<string, THREE.ColorRepresentation> = {
  columns: "#b99868",
  arches: "#d1a66a",
  seats_senator: "#8c3a2a",
  seats_equite: "#a97b3c",
  seats_plebs: "#c4a274",
  seats_matricidae: "#d8c79e",
  hypogeum: "#4a3524",
  hypogeumWall: "#3a2818",
  arena: "#8c6a3f",
  attic: "#9e8050",
  accent: "#c9a46b",
};
