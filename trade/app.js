// ============================================================
// 丝绸之路贸易网络 — 主脚本
// ============================================================

const $ = (id) => document.getElementById(id);

// ============ Tab 切换 ============
const tabs = document.querySelectorAll(".tab");
const views = document.querySelectorAll(".view");
tabs.forEach((tab) => {
  tab.addEventListener("click", () => {
    tabs.forEach((t) => t.classList.remove("active"));
    views.forEach((v) => v.classList.remove("active"));
    tab.classList.add("active");
    const target = tab.dataset.tab;
    $(`view-${target}`).classList.add("active");
  });
});

// ============ 时钟 ============
function updateClock() {
  const d = new Date();
  const pad = (n) => String(n).padStart(2, "0");
  $("clock").textContent = `${d.getFullYear()}-${pad(d.getMonth() + 1)}-${pad(d.getDate())}  ${pad(d.getHours())}:${pad(d.getMinutes())}`;
}
updateClock();
setInterval(updateClock, 30000);

// ============ 通用：城市查找 ============
const cityById = Object.fromEntries(CITIES.map((c) => [c.id, c]));

// ============ 渲染城市列表 ============
function renderCityList() {
  const list = $("cityList");
  list.innerHTML = "";
  CITIES.forEach((c) => {
    const div = document.createElement("div");
    div.className = "city-item";
    div.dataset.id = c.id;
    div.innerHTML = `
      <div class="city-flag">${c.flag}</div>
      <div class="city-meta">
        <div class="city-name">${c.name} <span style="color:var(--ink-soft);font-size:11px;">${c.en}</span></div>
        <div class="city-sub">${c.region} · ${c.era}</div>
      </div>`;
    div.addEventListener("click", () => openCity(c.id));
    list.appendChild(div);
  });
}

// ============ 渲染路线列表 ============
function renderRouteList() {
  const list = $("routeList");
  list.innerHTML = "";
  ROUTES.forEach((r) => {
    const from = cityById[r.from]?.name || "?";
    const to = cityById[r.to]?.name || "?";
    const div = document.createElement("div");
    div.className = "route-card";
    div.dataset.id = r.id;
    div.innerHTML = `
      <div class="r-name">${r.name}</div>
      <div class="r-from">${from} → ${to}</div>`;
    div.addEventListener("click", () => openRoute(r.id));
    list.appendChild(div);
  });
}

// ============ 渲染 SVG 地图 ============
const svgNS = "http://www.w3.org/2000/svg";

function renderMap() {
  const svg = $("mapSvg");
  svg.innerHTML = "";

  const defs = document.createElementNS(svgNS, "defs");
  defs.innerHTML = `
    <linearGradient id="seaGrad" x1="0" y1="0" x2="1" y2="1">
      <stop offset="0%"  stop-color="#1a1a3a"/>
      <stop offset="100%" stop-color="#0c0c24"/>
    </linearGradient>
    <radialGradient id="continentGrad" cx="50%" cy="50%" r="50%">
      <stop offset="0%"  stop-color="#3a2a4e"/>
      <stop offset="100%" stop-color="#1a0f2e"/>
    </radialGradient>
    <filter id="glow" x="-50%" y="-50%" width="200%" height="200%">
      <feGaussianBlur stdDeviation="3" result="b"/>
      <feMerge><feMergeNode in="b"/><feMergeNode in="SourceGraphic"/></feMerge>
    </filter>
  `;
  svg.appendChild(defs);

  // 背景海
  const sea = document.createElementNS(svgNS, "rect");
  sea.setAttribute("x", 0);
  sea.setAttribute("y", 0);
  sea.setAttribute("width", 1400);
  sea.setAttribute("height", 720);
  sea.setAttribute("fill", "url(#seaGrad)");
  svg.appendChild(sea);

  // 简化大陆轮廓（示意）
  const continents = [
    // 欧亚大陆
    "M 50 250 Q 100 180 250 180 Q 400 150 550 170 Q 700 160 820 200 Q 950 220 1050 230 Q 1150 260 1280 320 Q 1350 380 1320 480 Q 1300 540 1220 550 Q 1180 580 1130 560 Q 1050 540 960 560 Q 880 600 780 600 Q 650 620 560 600 Q 470 580 380 590 Q 280 610 180 580 Q 90 560 50 500 Q 20 400 50 250 Z",
    // 东南亚群岛
    "M 1000 620 Q 1060 600 1130 620 Q 1200 640 1180 680 Q 1100 700 1030 680 Q 990 660 1000 620 Z",
    // 北非
    "M 280 440 Q 350 430 420 460 Q 460 510 420 560 Q 340 590 280 560 Q 240 500 280 440 Z",
  ];
  continents.forEach((d) => {
    const p = document.createElementNS(svgNS, "path");
    p.setAttribute("d", d);
    p.setAttribute("fill", "url(#continentGrad)");
    p.setAttribute("stroke", "rgba(246,196,83,0.15)");
    p.setAttribute("stroke-width", 1);
    svg.appendChild(p);
  });

  // 经纬网格
  for (let x = 100; x < 1400; x += 100) {
    const line = document.createElementNS(svgNS, "line");
    line.setAttribute("x1", x); line.setAttribute("y1", 0);
    line.setAttribute("x2", x); line.setAttribute("y2", 720);
    line.setAttribute("stroke", "rgba(246,196,83,0.04)");
    svg.appendChild(line);
  }
  for (let y = 100; y < 720; y += 100) {
    const line = document.createElementNS(svgNS, "line");
    line.setAttribute("x1", 0); line.setAttribute("y1", y);
    line.setAttribute("x2", 1400); line.setAttribute("y2", y);
    line.setAttribute("stroke", "rgba(246,196,83,0.04)");
    svg.appendChild(line);
  }

  // 路线层
  const routeLayer = document.createElementNS(svgNS, "g");
  routeLayer.setAttribute("id", "routeLayer");
  svg.appendChild(routeLayer);

  // 路线：先画基线（半透明），再画动态描边
  ROUTES.forEach((r, idx) => {
    const from = cityById[r.from];
    const to = cityById[r.to];
    if (!from || !to) return;

    const pts = [from, ...(r.via || []).map((id) => cityById[id]).filter(Boolean), to];

    // 贝塞尔曲线（每段添加中点曲率）
    const d = buildSmoothPath(pts);

    const basePath = document.createElementNS(svgNS, "path");
    basePath.setAttribute("d", d);
    basePath.setAttribute("class", "route-line");
    basePath.setAttribute("stroke", r.color);
    basePath.setAttribute("data-id", r.id);
    basePath.addEventListener("mouseenter", () => highlightRoute(r.id, true));
    basePath.addEventListener("mouseleave", () => highlightRoute(r.id, false));
    basePath.addEventListener("click", () => openRoute(r.id));
    routeLayer.appendChild(basePath);

    // 动态描边（流动虚线）
    const flowPath = document.createElementNS(svgNS, "path");
    flowPath.setAttribute("d", d);
    flowPath.setAttribute("fill", "none");
    flowPath.setAttribute("stroke", r.color);
    flowPath.setAttribute("stroke-width", "2.5");
    flowPath.setAttribute("stroke-linecap", "round");
    flowPath.setAttribute("stroke-dasharray", "6 18");
    flowPath.setAttribute("opacity", "0.7");
    flowPath.style.pointerEvents = "none";
    flowPath.style.filter = "drop-shadow(0 0 4px " + r.color + ")";
    const anim = document.createElementNS(svgNS, "animate");
    anim.setAttribute("attributeName", "stroke-dashoffset");
    anim.setAttribute("from", "0");
    anim.setAttribute("to", "-48");
    anim.setAttribute("dur", (1.5 + idx * 0.15) + "s");
    anim.setAttribute("repeatCount", "indefinite");
    flowPath.appendChild(anim);
    routeLayer.appendChild(flowPath);

    // 移动的商队光点
    addCaravan(routeLayer, d, r.color, 0.5 + idx * 0.05);

    // 中途点标签
    if (pts.length >= 2) {
      const mid = midPoint(pts[0], pts[pts.length - 1]);
      const label = document.createElementNS(svgNS, "text");
      label.setAttribute("x", mid.x);
      label.setAttribute("y", mid.y - 8);
      label.setAttribute("class", "route-label");
      label.setAttribute("text-anchor", "middle");
      label.textContent = r.name;
      routeLayer.appendChild(label);
    }
  });

  // 城市节点层
  const cityLayer = document.createElementNS(svgNS, "g");
  cityLayer.setAttribute("id", "cityLayer");
  svg.appendChild(cityLayer);

  CITIES.forEach((c) => {
    const g = document.createElementNS(svgNS, "g");
    g.setAttribute("class", "city-node");
    g.setAttribute("transform", `translate(${c.x}, ${c.y})`);
    g.setAttribute("data-id", c.id);

    const outer = document.createElementNS(svgNS, "circle");
    outer.setAttribute("class", "outer");
    outer.setAttribute("r", 18);
    outer.setAttribute("stroke", c.flag.includes("🇨🇳") ? "rgba(246,196,83,0.6)" : "rgba(181,131,255,0.6)");
    g.appendChild(outer);

    const core = document.createElementNS(svgNS, "circle");
    core.setAttribute("class", "core");
    core.setAttribute("r", 6);
    g.appendChild(core);

    const pulse = document.createElementNS(svgNS, "circle");
    pulse.setAttribute("r", 6);
    pulse.setAttribute("fill", "none");
    pulse.setAttribute("stroke", "var(--gold)");
    pulse.setAttribute("stroke-width", "2");
    pulse.setAttribute("opacity", "0.6");
    const pa = document.createElementNS(svgNS, "animate");
    pa.setAttribute("attributeName", "r");
    pa.setAttribute("from", "6");
    pa.setAttribute("to", "24");
    pa.setAttribute("dur", "2.4s");
    pa.setAttribute("repeatCount", "indefinite");
    pulse.appendChild(pa);
    const pa2 = document.createElementNS(svgNS, "animate");
    pa2.setAttribute("attributeName", "opacity");
    pa2.setAttribute("from", "0.8");
    pa2.setAttribute("to", "0");
    pa2.setAttribute("dur", "2.4s");
    pa2.setAttribute("repeatCount", "indefinite");
    pulse.appendChild(pa2);
    g.appendChild(pulse);

    const txt = document.createElementNS(svgNS, "text");
    txt.setAttribute("y", 32);
    txt.textContent = c.name;
    g.appendChild(txt);

    g.addEventListener("click", () => openCity(c.id));
    g.addEventListener("mouseenter", () => {
      document.querySelectorAll(".city-item").forEach((el) => {
        el.classList.toggle("active", el.dataset.id === c.id);
      });
    });

    cityLayer.appendChild(g);
  });
}

function buildSmoothPath(pts) {
  if (pts.length < 2) return "";
  let d = `M ${pts[0].x} ${pts[0].y}`;
  for (let i = 1; i < pts.length; i++) {
    const prev = pts[i - 1];
    const curr = pts[i];
    const mx = (prev.x + curr.x) / 2;
    const my = (prev.y + curr.y) / 2;
    const dx = curr.x - prev.x;
    const curve = Math.min(80, Math.abs(dx) * 0.15);
    d += ` Q ${mx} ${my - curve} ${curr.x} ${curr.y}`;
  }
  return d;
}

function midPoint(a, b) {
  return { x: (a.x + b.x) / 2, y: (a.y + b.y) / 2 };
}

function addCaravan(layer, pathD, color, delay) {
  const circle = document.createElementNS(svgNS, "circle");
  circle.setAttribute("r", 3.5);
  circle.setAttribute("fill", color);
  circle.setAttribute("class", "caravan");
  circle.style.color = color;

  const anim = document.createElementNS(svgNS, "animateMotion");
  anim.setAttribute("dur", "6s");
  anim.setAttribute("repeatCount", "indefinite");
  anim.setAttribute("begin", `${delay}s`);
  const mpath = document.createElementNS(svgNS, "mpath");
  // 用唯一 id 关联路径
  const refPath = document.createElementNS(svgNS, "path");
  refPath.setAttribute("d", pathD);
  refPath.setAttribute("fill", "none");
  refPath.setAttribute("stroke", "none");
  const refId = "carref_" + Math.random().toString(36).slice(2, 8);
  refPath.setAttribute("id", refId);
  layer.appendChild(refPath);
  mpath.setAttributeNS("http://www.w3.org/1999/xlink", "xlink:href", "#" + refId);
  anim.appendChild(mpath);
  circle.appendChild(anim);
  layer.appendChild(circle);
}

function highlightRoute(routeId, on) {
  document.querySelectorAll(".route-line").forEach((el) => {
    el.classList.toggle("active", on && el.dataset.id === routeId);
  });
  document.querySelectorAll(".route-card").forEach((el) => {
    el.classList.toggle("active", on && el.dataset.id === routeId);
  });
  if (on) {
    const r = ROUTES.find((x) => x.id === routeId);
    if (r) $("routeText").textContent = r.text;
  } else {
    $("routeText").textContent = "鼠标悬停在路线上可查看这段贸易通道的故事。";
  }
}

// ============ 商品视图 ============
let currentCat = "all";

function renderGoodsCategories() {
  const wrap = $("goodsCategories");
  wrap.innerHTML = "";
  GOODS_CATEGORIES.forEach((c) => {
    const b = document.createElement("button");
    b.className = "goods-cat" + (c.id === currentCat ? " active" : "");
    b.textContent = c.name;
    b.addEventListener("click", () => {
      currentCat = c.id;
      renderGoodsCategories();
      renderGoods();
    });
    wrap.appendChild(b);
  });
}

function renderGoods() {
  const grid = $("goodsGrid");
  grid.innerHTML = "";
  const list = currentCat === "all" ? GOODS : GOODS.filter((g) => g.cat === currentCat);
  list.forEach((g, i) => {
    const card = document.createElement("div");
    card.className = "good-card";
    card.style.animationDelay = (i * 0.05) + "s";
    card.innerHTML = `
      <div class="good-icon">${g.icon}</div>
      <div class="good-name">${g.name} <span style="color:var(--ink-soft);font-size:12px;">${g.en}</span></div>
      <div class="good-sub">原产地：${g.origin}</div>
      <div>${g.tags.map((t) => `<span class="good-tag">${t}</span>`).join("")}</div>
    `;
    card.addEventListener("click", () => openGood(g.id));
    grid.appendChild(card);
  });
}

// ============ 文化视图 ============
function renderCulture() {
  const wrap = $("cultureFlow");
  wrap.innerHTML = "";
  CULTURE.forEach((c, i) => {
    const card = document.createElement("div");
    card.className = "culture-card";
    card.style.animationDelay = (i * 0.06) + "s";
    card.innerHTML = `
      <div class="flow"></div>
      <h3>${c.icon} ${c.name}</h3>
      <div class="origins">${c.origins}</div>
      <p>${c.desc}</p>
      <div class="flow-chips">${c.flow.map((s, idx) =>
        `<span class="chip">${s}</span>${idx < c.flow.length - 1 ? '<span class="arrow">→</span>' : ""}`
      ).join("")}</div>
    `;
    card.addEventListener("click", () => openCulture(c.id));
    wrap.appendChild(card);
  });
}

// ============ 时间线视图 ============
function renderTimeline() {
  const wrap = $("timeline");
  wrap.innerHTML = "";
  TIMELINE.forEach((t, i) => {
    const div = document.createElement("div");
    div.className = "t-event";
    div.style.animationDelay = (i * 0.06) + "s";
    div.innerHTML = `
      <div class="t-year">${t.year} · <span style="color:var(--ink-soft);">${t.tag}</span></div>
      <div class="t-title">${t.title}</div>
      <div class="t-desc">${t.desc}</div>
    `;
    div.addEventListener("click", () => openTimeline(t));
    wrap.appendChild(div);
  });
}

// ============ 详情弹窗 ============
const modal = $("modal");
const modalMask = $("modalMask");
const modalBody = $("modalBody");

function openModal(html) {
  modalBody.innerHTML = html;
  modalMask.classList.add("open");
}
function closeModal() {
  modalMask.classList.remove("open");
}
$("modalClose").addEventListener("click", closeModal);
modalMask.addEventListener("click", (e) => {
  if (e.target === modalMask) closeModal();
});
document.addEventListener("keydown", (e) => {
  if (e.key === "Escape") closeModal();
});

function openCity(id) {
  const c = cityById[id];
  if (!c) return;
  const relatedRoutes = ROUTES.filter((r) => r.from === id || r.to === id || (r.via || []).includes(id));
  const html = `
    <h2>${c.flag} ${c.name}</h2>
    <div class="m-sub">${c.en} · ${c.region} · ${c.era}</div>
    <div class="m-section">
      <h3>📖 城市简史</h3>
      <p>${c.desc}</p>
    </div>
    <div class="m-section">
      <h3>📊 基本信息</h3>
      <div class="kv">
        <div class="k">所在区域</div><div class="v">${c.region}</div>
        <div class="k">兴盛时期</div><div class="v">${c.era}</div>
        <div class="k">人口规模</div><div class="v">${c.population}</div>
      </div>
    </div>
    <div class="m-section">
      <h3>📦 主要商品</h3>
      <div class="m-tags">${c.keyGoods.map((x) => `<span class="chip">${x}</span>`).join("")}</div>
    </div>
    <div class="m-section">
      <h3>🎭 文化印记</h3>
      <div class="m-tags">${c.culture.map((x) => `<span class="chip">${x}</span>`).join("")}</div>
    </div>
    <div class="m-section">
      <h3>🏛️ 重要史迹</h3>
      ${c.notable.map((x) => `<p>· ${x}</p>`).join("")}
    </div>
    <div class="m-section">
      <h3>🧭 经过此城的商路</h3>
      ${relatedRoutes.length ? relatedRoutes.map((r) => {
        const from = cityById[r.from]?.name;
        const to = cityById[r.to]?.name;
        return `<p>· <b style="color:var(--gold)">${r.name}</b> （${from} → ${to}）</p>`;
      }).join("") : "<p>暂无记录</p>"}
    </div>
  `;
  openModal(html);
  // 高亮地图节点
  document.querySelectorAll(".city-node").forEach((n) => n.classList.remove("active"));
  const node = document.querySelector(`.city-node[data-id="${id}"]`);
  if (node) node.classList.add("active");
}

function openRoute(id) {
  const r = ROUTES.find((x) => x.id === id);
  if (!r) return;
  const from = cityById[r.from];
  const to = cityById[r.to];
  const via = (r.via || []).map((vid) => cityById[vid]?.name).filter(Boolean);
  const fullPath = [from?.name, ...via, to?.name].filter(Boolean);
  const html = `
    <h2>🧭 ${r.name}</h2>
    <div class="m-sub">${from?.name} → ${to?.name}</div>
    <div class="m-section">
      <h3>📖 商路故事</h3>
      <p>${r.text}</p>
    </div>
    <div class="m-section">
      <h3>🗺️ 途经节点</h3>
      <div class="m-flow">
        ${fullPath.map((n, i) => `<span>${n}</span>${i < fullPath.length - 1 ? '<span class="arrow">→</span>' : ""}`).join("")}
      </div>
    </div>
    <div class="m-section">
      <h3>📦 流动商品</h3>
      <div class="m-tags">${r.goods.map((x) => `<span class="chip">${x}</span>`).join("")}</div>
    </div>
    <div class="m-section">
      <h3>🎨 路线类型</h3>
      <p>· 主类型：${r.type === "silk" ? "丝绸东出" : r.type === "spice" ? "香料西来" : r.type === "jade" ? "玉石流转" : "技术传播"}</p>
      <p>· 代表色：<span style="display:inline-block;width:12px;height:12px;border-radius:50%;background:${r.color};box-shadow:0 0 8px ${r.color};"></span> ${r.color}</p>
    </div>
  `;
  openModal(html);
  highlightRoute(id, true);
}

function openGood(id) {
  const g = GOODS.find((x) => x.id === id);
  if (!g) return;
  const html = `
    <h2>${g.icon} ${g.name}</h2>
    <div class="m-sub">${g.en} · 原产地：${g.origin}</div>
    <div class="m-section">
      <h3>📖 商品故事</h3>
      <p>${g.desc}</p>
    </div>
    <div class="m-section">
      <h3>🧭 流动路径</h3>
      ${g.flow.map((f) => `<p>· ${f}</p>`).join("")}
    </div>
    <div class="m-section">
      <h3>🏷️ 标签</h3>
      <div class="m-tags">${g.tags.map((x) => `<span class="chip">${x}</span>`).join("")}</div>
    </div>
    <div class="m-section">
      <h3>🎭 文化影响</h3>
      <p>${g.culture}</p>
    </div>
  `;
  openModal(html);
}

function openCulture(id) {
  const c = CULTURE.find((x) => x.id === id);
  if (!c) return;
  const html = `
    <h2>${c.icon} ${c.name}</h2>
    <div class="m-sub">${c.origins}</div>
    <div class="m-section">
      <h3>📖 文化流动</h3>
      <p>${c.desc}</p>
    </div>
    <div class="m-section">
      <h3>🧭 传播路径</h3>
      <div class="m-flow">
        ${c.flow.map((n, i) => `<span>${n}</span>${i < c.flow.length - 1 ? '<span class="arrow">→</span>' : ""}`).join("")}
      </div>
    </div>
  `;
  openModal(html);
}

function openTimeline(t) {
  const html = `
    <h2>⏳ ${t.title}</h2>
    <div class="m-sub">${t.year} · ${t.tag}</div>
    <div class="m-section">
      <h3>📖 历史故事</h3>
      <p>${t.desc}</p>
    </div>
  `;
  openModal(html);
}

// ============ 初始化 ============
renderCityList();
renderRouteList();
renderMap();
renderGoodsCategories();
renderGoods();
renderCulture();
renderTimeline();
