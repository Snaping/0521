import * as THREE from "three";
import { useMemo } from "react";

interface ArchOptions {
  width: number;
  height: number;
  depth: number;
  thickness: number;
  segments?: number;
}

export function useArchGeometry({
  width,
  height,
  depth,
  thickness,
  segments = 16,
}: ArchOptions) {
  return useMemo(() => {
    const outer = new THREE.Shape();
    const w = width;
    const h = height;
    const r = w / 2;
    outer.moveTo(-w / 2, 0);
    outer.lineTo(-w / 2, h - r);
    outer.absarc(0, h - r, r, Math.PI, 0, true);
    outer.lineTo(w / 2, 0);
    outer.lineTo(-w / 2, 0);

    const inner = new THREE.Path();
    const iw = w - thickness * 2;
    const ih = h - thickness;
    const ir = iw / 2;
    inner.moveTo(-iw / 2, 0);
    inner.lineTo(-iw / 2, ih - ir);
    inner.absarc(0, ih - ir, ir, Math.PI, 0, true);
    inner.lineTo(iw / 2, 0);
    inner.lineTo(-iw / 2, 0);

    outer.holes.push(inner);

    const geom = new THREE.ExtrudeGeometry(outer, {
      depth,
      bevelEnabled: false,
      curveSegments: segments,
    });
    geom.center();
    geom.rotateY(Math.PI / 2);
    return geom;
  }, [width, height, depth, thickness, segments]);
}

interface RingOptions {
  innerRadiusX: number;
  innerRadiusZ: number;
  outerRadiusX: number;
  outerRadiusZ: number;
  yBottom: number;
  yTop: number;
  segments?: number;
}

export function useEllipseRingGeometry({
  innerRadiusX,
  innerRadiusZ,
  outerRadiusX,
  outerRadiusZ,
  yBottom,
  yTop,
  segments = 64,
}: RingOptions) {
  return useMemo(() => {
    const shape = new THREE.Shape();
    const path = new THREE.Path();
    for (let i = 0; i <= segments; i++) {
      const a = (i / segments) * Math.PI * 2;
      const x = Math.cos(a) * outerRadiusX;
      const z = Math.sin(a) * outerRadiusZ;
      if (i === 0) shape.moveTo(x, z);
      else shape.lineTo(x, z);
    }
    for (let i = 0; i <= segments; i++) {
      const a = (i / segments) * Math.PI * 2;
      const x = Math.cos(a) * innerRadiusX;
      const z = Math.sin(a) * innerRadiusZ;
      if (i === 0) path.moveTo(x, z);
      else path.lineTo(x, z);
    }
    shape.holes.push(path);
    const geom = new THREE.ExtrudeGeometry(shape, {
      depth: yTop - yBottom,
      bevelEnabled: false,
      curveSegments: 2,
    });
    geom.translate(0, 0, yBottom);
    geom.rotateX(-Math.PI / 2);
    return geom;
  }, [innerRadiusX, innerRadiusZ, outerRadiusX, outerRadiusZ, yBottom, yTop, segments]);
}
