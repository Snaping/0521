(function () {
  "use strict";

  const canvas = document.getElementById("tree-canvas");
  const ctx = canvas.getContext("2d");

  const state = {
    depth: 9,
    angle: 28,
    ratio: 0.75,
    length: 140,
    branches: 2,
    thickness: 0.7,
    jitter: 0,
    colorTrunk: "#6b3f1d",
    colorLeaf: "#6fcf7f",
    animate: false,
    leaves: true,
    branchCount: 0,
    animationProgress: 1,
    animationId: null,
  };

  const PRESETS = {
    willow: {
      depth: 10,
      angle: 45,
      ratio: 0.82,
      length: 160,
      branches: 2,
      thickness: 0.55,
      jitter: 0.15,
      colorTrunk: "#5c4023",
      colorLeaf: "#a8d5a0",
      leaves: true,
    },
    pine: {
      depth: 8,
      angle: 18,
      ratio: 0.65,
      length: 170,
      branches: 2,
      thickness: 0.8,
      jitter: 0.02,
      colorTrunk: "#4a3520",
      colorLeaf: "#2d7a3e",
      leaves: true,
    },
    oak: {
      depth: 9,
      angle: 35,
      ratio: 0.72,
      length: 130,
      branches: 3,
      thickness: 0.72,
      jitter: 0.08,
      colorTrunk: "#6b3f1d",
      colorLeaf: "#6fcf7f",
      leaves: true,
    },
    bush: {
      depth: 7,
      angle: 55,
      ratio: 0.78,
      length: 110,
      branches: 4,
      thickness: 0.65,
      jitter: 0.2,
      colorTrunk: "#7a5230",
      colorLeaf: "#88d498",
      leaves: true,
    },
    symmetric: {
      depth: 8,
      angle: 25,
      ratio: 0.7,
      length: 150,
      branches: 2,
      thickness: 0.7,
      jitter: 0,
      colorTrunk: "#6b3f1d",
      colorLeaf: "#6fcf7f",
      leaves: true,
    },
    chaos: {
      depth: 10,
      angle: 38,
      ratio: 0.7,
      length: 140,
      branches: 5,
      thickness: 0.6,
      jitter: 0.3,
      colorTrunk: "#8b4513",
      colorLeaf: "#90ee90",
      leaves: true,
    },
  };

  function resizeCanvas() {
    const dpr = window.devicePixelRatio || 1;
    const rect = canvas.parentElement.getBoundingClientRect();
    const w = Math.max(1, rect.width);
    const h = Math.max(1, rect.height);
    canvas.width = w * dpr;
    canvas.height = h * dpr;
    canvas.style.width = w + "px";
    canvas.style.height = h + "px";
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    return { width: w, height: h };
  }

  function lerpColor(hex1, hex2, t) {
    const c1 = hexToRgb(hex1);
    const c2 = hexToRgb(hex2);
    const r = Math.round(c1.r + (c2.r - c1.r) * t);
    const g = Math.round(c1.g + (c2.g - c1.g) * t);
    const b = Math.round(c1.b + (c2.b - c1.b) * t);
    return `rgb(${r},${g},${b})`;
  }

  function hexToRgb(hex) {
    const h = hex.replace("#", "");
    return {
      r: parseInt(h.substring(0, 2), 16),
              g: parseInt(h.substring(2, 4), 16),
              b: parseInt(h.substring(4, 6), 16),
    };
  }

  function drawTree(startX, startY, length, angleDeg, thickness, currentDepth, maxDepth) {
    if (currentDepth > maxDepth || length < 1) return;

    state.branchCount++;

    const angleRad = (angleDeg * Math.PI) / 180;
    const endX = startX + length * Math.sin(angleRad);
    const endY = startY - length * Math.cos(angleRad);

    const depthRatio = currentDepth / maxDepth;
    const color = lerpColor(state.colorTrunk, state.colorLeaf, depthRatio);

    ctx.beginPath();
    ctx.moveTo(startX, startY);
    ctx.lineTo(endX, endY);
    ctx.strokeStyle = color;
    ctx.lineWidth = thickness;
    ctx.lineCap = "round";
    ctx.stroke();

    if (state.leaves && currentDepth >= maxDepth - 2) {
      drawLeaf(endX, endY, thickness, depthRatio);
    }

    if (currentDepth === maxDepth) return;

    const nextLength = length * state.ratio;
    const nextThickness = thickness * state.thickness;

    const branchCount = state.branches;

    for (let i = 0; i < branchCount; i++) {
      let branchAngle;
      if (branchCount === 1) {
        branchAngle = angleDeg;
      } else {
        const t = branchCount === 1 ? 0 : i / (branchCount - 1);
        branchAngle = angleDeg - state.angle + t * 2 * state.angle;
      }

      if (state.jitter > 0) {
        branchAngle += (Math.random() - 0.5) * 2 * state.jitter * 30;
      }

      const jitteredLength = nextLength * (1 + (Math.random() - 0.5) * state.jitter);

      drawTree(endX, endY, jitteredLength, branchAngle, nextThickness, currentDepth + 1, maxDepth);
    }
  }

  function drawLeaf(x, y, thickness, depthRatio) {
    const leafSize = Math.max(2, 8 - depthRatio * 6);
    ctx.beginPath();
    ctx.arc(x, y, leafSize, 0, Math.PI * 2);
    ctx.fillStyle = state.colorLeaf + "80";
    ctx.fill();
  }

  function render() {
    const { width, height } = resizeCanvas();
    ctx.clearRect(0, 0, width, height);

    state.branchCount = 0;

    const groundY = height - 20;
    const centerX = width / 2;

    const effectiveDepth = state.animate
      ? Math.ceil(state.depth * state.animationProgress)
      : state.depth;

    drawTree(centerX, groundY, state.length, 0, 10, 0, effectiveDepth);

    document.getElementById("meta-branches").textContent = state.branchCount;
    document.getElementById("meta-depth").textContent = effectiveDepth;
  }

  function startAnimation() {
    state.animationProgress = 0;
    const duration = 1500;
    const startTime = performance.now();

    function tick(now) {
      const elapsed = now - startTime;
      state.animationProgress = Math.min(1, elapsed / duration);
      render();
      if (state.animationProgress < 1) {
        state.animationId = requestAnimationFrame(tick);
      } else {
        state.animationId = null;
      }
    }
    state.animationId = requestAnimationFrame(tick);
  }

  function updateOutputs() {
    document.getElementById("out-depth").textContent = state.depth;
    document.getElementById("out-angle").textContent = state.angle;
    document.getElementById("out-ratio").textContent = state.ratio.toFixed(2);
    document.getElementById("out-length").textContent = state.length;
    document.getElementById("out-branches").textContent = state.branches;
    document.getElementById("out-thickness").textContent = state.thickness.toFixed(2);
    document.getElementById("out-jitter").textContent = state.jitter.toFixed(2);
  }

  function bindControls() {
    const bindings = [
      { id: "depth", key: "depth", parse: parseInt },
      { id: "angle", key: "angle", parse: parseFloat },
      { id: "ratio", key: "ratio", parse: parseFloat },
      { id: "length", key: "length", parse: parseInt },
      { id: "branches", key: "branches", parse: parseInt },
      { id: "thickness", key: "thickness", parse: parseFloat },
      { id: "jitter", key: "jitter", parse: parseFloat },
    ];

    bindings.forEach(({ id, key, parse }) => {
      const el = document.getElementById(id);
      el.addEventListener("input", () => {
        state[key] = parse(el.value);
        updateOutputs();
        if (state.animate && !state.animationId) {
          startAnimation();
        } else {
          render();
        }
      });
    });

    document.getElementById("color-trunk").addEventListener("input", (e) => {
      state.colorTrunk = e.target.value;
      render();
    });

    document.getElementById("color-leaf").addEventListener("input", (e) => {
      state.colorLeaf = e.target.value;
      render();
    });

    document.getElementById("animate").addEventListener("change", (e) => {
      state.animate = e.target.checked;
    });

    document.getElementById("leaves").addEventListener("change", (e) => {
      state.leaves = e.target.checked;
      render();
    });

    document.getElementById("btn-reset").addEventListener("click", () => {
      applyPreset({
        depth: 9,
        angle: 28,
        ratio: 0.75,
        length: 140,
        branches: 2,
        thickness: 0.7,
        jitter: 0,
        colorTrunk: "#6b3f1d",
        colorLeaf: "#6fcf7f",
        leaves: true,
        animate: false,
      });
    });

    document.getElementById("btn-random").addEventListener("click", () => {
      state.depth = Math.floor(Math.random() * 9) + 4;
      state.angle = Math.floor(Math.random() * 60) + 10;
      state.ratio = (Math.random() * 0.4) + 0.55;
      state.length = Math.floor(Math.random() * 140) + 60;
      state.branches = Math.floor(Math.random() * 4) + 2;
      state.thickness = (Math.random() * 0.4) + 0.5;
      state.jitter = Math.random() * 0.25;
      state.colorTrunk = randomColor();
      state.colorLeaf = randomColor();
      syncInputsFromState();
      updateOutputs();
      render();
    });

    document.getElementById("btn-download").addEventListener("click", () => {
      const link = document.createElement("a");
      link.download = "fractal-tree.png";
      link.href = canvas.toDataURL("image/png");
      link.click();
    });

    document.querySelectorAll(".preset").forEach((btn) => {
      btn.addEventListener("click", () => {
        const name = btn.dataset.preset;
        if (PRESETS[name]) applyPreset(PRESETS[name]);
      });
    });
  }

  function randomColor() {
    const h = Math.floor(Math.random() * 360);
    const s = Math.floor(Math.random() * 40) + 40;
    const l = Math.floor(Math.random() * 30) + 35;
    return hslToHex(h, s, l);
  }

  function hslToHex(h, s, l) {
    s /= 100;
    l /= 100;
    const k = (n) => (n + h / 30) % 12;
    const a = s * Math.min(l, 1 - l);
    const f = (n) => l - a * Math.max(-1, Math.min(k(n) - 3, Math.min(9 - k(n), 1)));
    const toHex = (x) => {
      const hex = Math.round(255 * x).toString(16);
      return hex.length === 1 ? "0" + hex : hex;
    };
    return "#" + toHex(f(0)) + toHex(f(8)) + toHex(f(4));
  }

  function applyPreset(preset) {
    Object.assign(state, preset);
    syncInputsFromState();
    updateOutputs();
    render();
  }

  function syncInputsFromState() {
    document.getElementById("depth").value = state.depth;
    document.getElementById("angle").value = state.angle;
    document.getElementById("ratio").value = state.ratio;
    document.getElementById("length").value = state.length;
    document.getElementById("branches").value = state.branches;
    document.getElementById("thickness").value = state.thickness;
    document.getElementById("jitter").value = state.jitter;
    document.getElementById("color-trunk").value = state.colorTrunk;
    document.getElementById("color-leaf").value = state.colorLeaf;
    document.getElementById("animate").checked = !!state.animate;
    document.getElementById("leaves").checked = !!state.leaves;
  }

  function init() {
    bindControls();
    syncInputsFromState();
    updateOutputs();
    render();
    window.addEventListener("resize", render);
  }

  if (document.readyState === "loading") {
    document.addEventListener("DOMContentLoaded", init);
  } else {
    init();
  }
})();
