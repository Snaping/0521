import { Canvas } from "@react-three/fiber";
import { OrbitControls, Stars } from "@react-three/drei";
import { EffectComposer, Bloom, ToneMapping } from "@react-three/postprocessing";
import { ToneMappingMode } from "postprocessing";
import { useSceneStore, ViewMode } from "@/store/scene";
import { Suspense, useMemo } from "react";
import ColosseumModel from "./ColosseumModel";

export default function ColosseumScene() {
  const viewMode = useSceneStore((s) => s.viewMode);
  const autoRotate = useSceneStore((s) => s.autoRotate);

  const cameraConfig = useMemo(() => {
    switch (viewMode) {
      case "section":
        return {
          position: [10, 4, 10] as [number, number, number],
          fov: 45,
        };
      case "underground":
        return {
          position: [0, -4, 12] as [number, number, number],
          fov: 50,
        };
      case "closeup":
        return {
          position: [8, 2, 8] as [number, number, number],
          fov: 38,
        };
      case "full":
      default:
        return {
          position: [14, 8, 14] as [number, number, number],
          fov: 45,
        };
    }
  }, [viewMode]);

  return (
    <Canvas
      shadows
      dpr={[1, 2]}
      camera={{
        position: cameraConfig.position,
        fov: cameraConfig.fov,
        near: 0.1,
        far: 200,
      }}
      key={viewMode}
      gl={{ antialias: true }}
    >
      <color attach="background" args={["#0c0a08"]} />
      <fog attach="fog" args={["#0c0a08", 22, 60]} />

      <Suspense fallback={null}>
        <ambientLight intensity={0.35} color="#d9d3c7" />
        <directionalLight
          position={[10, 18, 8]}
          intensity={1.3}
          color="#fff2d6"
          castShadow
          shadow-mapSize-width={2048}
          shadow-mapSize-height={2048}
          shadow-camera-left={-18}
          shadow-camera-right={18}
          shadow-camera-top={18}
          shadow-camera-bottom={-18}
        />
        <directionalLight
          position={[-12, 6, -10]}
          intensity={0.35}
          color="#8a6a3a"
        />
        <hemisphereLight args={["#c9a46b", "#2a1a0e", 0.4]} />

        <Stars
          radius={80}
          depth={40}
          count={1200}
          factor={3}
          saturation={0}
          fade
          speed={0.3}
        />

        <Ground />

        <ColosseumModel />

        <EffectComposer multisampling={0}>
          <Bloom
            intensity={0.55}
            luminanceThreshold={0.6}
            luminanceSmoothing={0.3}
            mipmapBlur
          />
          <ToneMapping mode={ToneMappingMode.ACES_FILMIC} />
        </EffectComposer>
      </Suspense>

      <OrbitControls
        makeDefault
        enableDamping
        dampingFactor={0.08}
        minDistance={4}
        maxDistance={35}
        maxPolarAngle={Math.PI / 2 + 0.25}
        minPolarAngle={0.1}
        autoRotate={autoRotate}
        autoRotateSpeed={0.35}
      />
    </Canvas>
  );
}

function Ground() {
  return (
    <mesh rotation={[-Math.PI / 2, 0, 0]} position={[0, -1.2, 0]} receiveShadow>
      <circleGeometry args={[40, 64]} />
      <meshStandardMaterial color="#1a1410" roughness={1} metalness={0} />
    </mesh>
  );
}
