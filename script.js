/* Clarity by Halcyon — navigacija, razkrivanje ob drsenju, galerija, prizor reke.
   Brez knjižnic; deluje na file:// in prek strežnika. */
(function () {
  "use strict";
  document.documentElement.classList.add("js");

  /* ── Glava: ozadje po drsenju + mobilni meni ── */
  var header = document.getElementById("siteHeader");
  var toggle = document.getElementById("navToggle");
  var toggleLabel = document.getElementById("navToggleLabel");
  var toggleIcon = toggle.querySelector("use");
  var menu = document.getElementById("navMenu");

  function onScroll() {
    header.classList.toggle("is-scrolled", window.scrollY > 8);
  }
  onScroll();
  window.addEventListener("scroll", onScroll, { passive: true });

  function setMenu(open) {
    header.classList.toggle("is-open", open);
    toggle.setAttribute("aria-expanded", String(open));
    toggleLabel.textContent = open ? "Zapri meni" : "Odpri meni";
    toggleIcon.setAttribute("href", open ? "#i-close" : "#i-menu");
  }
  toggle.addEventListener("click", function () {
    setMenu(toggle.getAttribute("aria-expanded") !== "true");
  });
  menu.addEventListener("click", function (e) {
    if (e.target.closest("a")) setMenu(false);
  });
  document.addEventListener("keydown", function (e) {
    if (e.key === "Escape" && header.classList.contains("is-open")) {
      setMenu(false);
      toggle.focus();
    }
  });
  window.matchMedia("(min-width: 960px)").addEventListener("change", function () { setMenu(false); });

  /* ── Označi aktivno sekcijo v navigaciji ── */
  var links = Array.prototype.slice.call(document.querySelectorAll(".nav-links a"));
  var byId = {};
  links.forEach(function (a) { byId[a.getAttribute("href").slice(1)] = a; });

  if ("IntersectionObserver" in window) {
    var spy = new IntersectionObserver(function (entries) {
      entries.forEach(function (entry) {
        if (!entry.isIntersecting) return;
        links.forEach(function (a) { a.removeAttribute("aria-current"); });
        var link = byId[entry.target.id];
        if (link) link.setAttribute("aria-current", "true");
      });
    }, { rootMargin: "-45% 0px -50% 0px" });
    document.querySelectorAll("main section[id]").forEach(function (s) { spy.observe(s); });

    /* ── Razkrivanje: zamegljena kartica v feedu in stolpci rezultatov ── */
    var reveal = new IntersectionObserver(function (entries) {
      entries.forEach(function (entry) {
        if (entry.isIntersecting) {
          entry.target.classList.add("is-in");
          reveal.unobserve(entry.target);
        }
      });
    }, { threshold: 0.45 });
    document.querySelectorAll("[data-reveal], .compare").forEach(function (el) { reveal.observe(el); });
  } else {
    document.querySelectorAll("[data-reveal], .compare").forEach(function (el) { el.classList.add("is-in"); });
  }

  /* ── Galerija: lightbox z <dialog> ── */
  var box = document.getElementById("lightbox");
  if (!box || typeof box.showModal !== "function") return;

  var lbImg = document.getElementById("lbImg");
  var lbCaption = document.getElementById("lbCaption");
  var figures = Array.prototype.slice.call(document.querySelectorAll(".gallery figure"));
  var items = figures.map(function (fig) {
    var img = fig.querySelector("img");
    return { src: fig.querySelector(".gallery-btn").getAttribute("data-full") || img.src, alt: img.alt, caption: fig.querySelector("figcaption").textContent };
  });
  var current = 0;
  var opener = null;

  function show(i) {
    current = (i + items.length) % items.length;
    var it = items[current];
    lbImg.src = it.src;
    lbImg.alt = it.alt;
    lbCaption.textContent = it.caption;
  }

  figures.forEach(function (fig, i) {
    fig.querySelector(".gallery-btn").addEventListener("click", function () {
      opener = this;
      show(i);
      box.showModal();
    });
  });

  document.getElementById("lbClose").addEventListener("click", function () { box.close(); });
  document.getElementById("lbPrev").addEventListener("click", function () { show(current - 1); });
  document.getElementById("lbNext").addEventListener("click", function () { show(current + 1); });

  box.addEventListener("click", function (e) {
    if (e.target === box) box.close(); /* klik na temno ozadje */
  });
  box.addEventListener("keydown", function (e) {
    if (e.key === "ArrowLeft") show(current - 1);
    if (e.key === "ArrowRight") show(current + 1);
  });
  box.addEventListener("close", function () {
    if (opener) opener.focus();
  });
})();

/* ── Reka ob svitu: paralaksa plasti, valovanje vode, kresnice in vodomec.
   Ena sama zanka requestAnimationFrame za vse. Ob skritem zavihku se ustavi,
   ob prefers-reduced-motion se prizor nariše enkrat in miruje. ── */
(function () {
  "use strict";
  var ffCanvas = document.getElementById("firefliesCanvas");
  var rvCanvas = document.getElementById("riverCanvas");
  var hero = document.getElementById("vrh");
  if (!ffCanvas || !rvCanvas || !hero) return;
  var ffx = ffCanvas.getContext("2d");
  var rvx = rvCanvas.getContext("2d");
  if (!ffx || !rvx) return;

  var scene = document.getElementById("scene");
  var forest = scene.querySelector(".mid-forest");
  var sun = scene.querySelector(".scene-sun");
  var layers = Array.prototype.slice.call(scene.querySelectorAll(".scene-layer[data-depth]")).map(function (el) {
    return { el: el, depth: parseFloat(el.getAttribute("data-depth")) || 0 };
  });

  var reducedMQ = window.matchMedia ? window.matchMedia("(prefers-reduced-motion: reduce)") : null;
  function reduced() { return !!(reducedMQ && reducedMQ.matches); }
  function rand(a, b) { return a + Math.random() * (b - a); }
  function clamp(v, a, b) { return v < a ? a : v > b ? b : v; }

  /* Mehak sij kresnice, narisan enkrat in nato samo kopiran */
  var glow = document.createElement("canvas");
  glow.width = glow.height = 64;
  (function () {
    var g = glow.getContext("2d");
    var grad = g.createRadialGradient(32, 32, 0, 32, 32, 32);
    grad.addColorStop(0, "rgba(255, 246, 200, 1)");
    grad.addColorStop(0.12, "rgba(255, 222, 130, 0.9)");
    grad.addColorStop(0.35, "rgba(247, 170, 60, 0.28)");
    grad.addColorStop(1, "rgba(247, 148, 29, 0)");
    g.fillStyle = grad;
    g.fillRect(0, 0, 64, 64);
  })();

  var W = 0, H = 0, dpr = 1;          /* okno (kresnice) */
  var RW = 0, RH = 0, horizonY = 0, sunX = 0, birdScale = 1;
  var scrollY = window.scrollY || 0, appliedScroll = -1;
  var pageFlies = [], heroFlies = [], streaks = [], rings = [], drops = [];
  var bird = null, nextBirdAt = 0, clock = 0;
  var raf = 0, lastTs = 0, lastDraw = 0;

  function makeFly(x0, y0, x1, y1, depth) {
    return {
      x: rand(x0, x1), y: rand(y0, y1), a: rand(0, Math.PI * 2),
      sp: rand(6, 16), turn: rand(-0.6, 0.6), ph: rand(0, Math.PI * 2),
      rate: rand(0.35, 0.8), size: rand(10, 22), depth: depth ? rand(0.04, 0.16) : 0,
      bx0: x0, by0: y0, bx1: x1, by1: y1
    };
  }

  function measure() {
    dpr = Math.min(2, window.devicePixelRatio || 1);
    W = window.innerWidth;
    H = window.innerHeight;
    ffCanvas.width = Math.round(W * dpr);
    ffCanvas.height = Math.round(H * dpr);
    ffx.setTransform(dpr, 0, 0, dpr, 0, 0);

    RW = scene.clientWidth;
    RH = scene.clientHeight;
    rvCanvas.width = Math.round(RW * dpr);
    rvCanvas.height = Math.round(RH * dpr);
    rvx.setTransform(dpr, 0, 0, dpr, 0, 0);
    /* SVG nima offsetTop: obzorje je spodnji rob gozda, merjeno glede na canvas v isti plasti */
    horizonY = forest.getBoundingClientRect().bottom - rvCanvas.getBoundingClientRect().top;
    sunX = sun.offsetLeft;
    birdScale = clamp(RW / 1000, 0.85, 1.4);

    var n = clamp(Math.round((W * H) / 30000), 22, 58);
    pageFlies = [];
    for (var i = 0; i < n; i++) pageFlies.push(makeFly(0, 0, W, H, true));
    heroFlies = [];
    var hn = clamp(Math.round(RW / 110), 6, 14);
    for (var j = 0; j < hn; j++) heroFlies.push(makeFly(0, horizonY - RH * 0.14, RW, horizonY + (RH - horizonY) * 0.55, false));

    var waterH = RH - horizonY;
    var sn = clamp(Math.round(RW / 8), 60, 190);
    streaks = [];
    for (var k = 0; k < sn; k++) {
      var d = Math.pow(Math.random(), 1.7);
      var inColumn = k % 3 === 0;
      var x = inColumn ? sunX + (Math.random() + Math.random() + Math.random() - 1.5) * (30 + d * 140) : rand(0, RW);
      streaks.push({
        d: d, x: x, y: horizonY + 3 + d * waterH * 0.85,
        len: (inColumn ? 4 : 6) + d * rand(10, 46), sp: (0.6 + d * 3.5) * (Math.random() < 0.5 ? 1 : 0.6),
        a: rand(0.06, 0.24) * (inColumn ? 1.6 : 1), ph: rand(0, Math.PI * 2), warm: inColumn
      });
    }
  }

  /* ── Kresnice ── */
  function stepFly(f, dt) {
    f.turn += rand(-1, 1) * dt * 1.2;
    f.turn = clamp(f.turn, -0.9, 0.9);
    f.a += f.turn * dt;
    f.x += Math.cos(f.a) * f.sp * dt;
    f.y += Math.sin(f.a) * f.sp * dt * 0.7;
    var w = f.bx1 - f.bx0, h = f.by1 - f.by0;
    if (f.x < f.bx0 - 20) f.x += w + 40; else if (f.x > f.bx1 + 20) f.x -= w + 40;
    if (f.y < f.by0) { f.y = f.by0; f.a = -f.a; } else if (f.y > f.by1) { f.y = f.by1; f.a = -f.a; }
  }
  function flyAlpha(f, t) {
    if (reduced()) return 0.45;
    var b = 0.5 + 0.5 * Math.sin(t * f.rate * 2 + f.ph);
    return 0.08 + 0.92 * b * b * b;
  }
  function drawFly(ctx, f, x, y, t) {
    var a = flyAlpha(f, t);
    var s = f.size * (0.75 + 0.35 * a);
    ctx.globalAlpha = a;
    ctx.drawImage(glow, x - s / 2, y - s / 2, s, s);
  }

  /* ── Vodomec (pogled od strani, kljun v smeri +x) ── */
  function ellipse(ctx, x, y, rx, ry, rot) {
    ctx.beginPath();
    ctx.ellipse(x, y, rx, ry, rot || 0, 0, Math.PI * 2);
    ctx.fill();
  }
  function drawBird(ctx, x, y, dir, ang, wing, folded, alpha, flip) {
    ctx.save();
    ctx.globalAlpha = alpha;
    ctx.translate(x, y);
    ctx.scale(dir * birdScale, (flip ? -1 : 1) * birdScale);
    ctx.rotate(ang);
    ctx.fillStyle = "#0E6E7C";
    ctx.beginPath();
    ctx.moveTo(-7.5, -1.6); ctx.lineTo(-18, -0.6); ctx.lineTo(-18, 1.8); ctx.lineTo(-7.5, 2.6);
    ctx.fill();
    ctx.fillStyle = "#1E9FB2"; ellipse(ctx, 0, 0.3, 9.5, 4.6);
    ctx.fillStyle = "#EE8A22"; ellipse(ctx, 1.8, 2.3, 7.4, 2.5);
    ctx.fillStyle = "#178C9E";
    ctx.beginPath(); ctx.arc(8.4, -1.2, 4.7, 0, Math.PI * 2); ctx.fill();
    ctx.fillStyle = "#EE8A22"; ellipse(ctx, 10.2, 0.5, 2.6, 1.1);
    ctx.fillStyle = "rgba(240, 236, 224, 0.9)"; ellipse(ctx, 5.6, 0.9, 1.3, 0.9);
    ctx.fillStyle = "#0B0F10";
    ctx.beginPath(); ctx.moveTo(11.8, -2.7); ctx.lineTo(23, -0.5); ctx.lineTo(11.8, 0.9); ctx.fill();
    ctx.fillStyle = "#020505";
    ctx.beginPath(); ctx.arc(10.3, -2.1, 0.8, 0, Math.PI * 2); ctx.fill();
    ctx.strokeStyle = "#8DEBF5"; ctx.lineWidth = 1.1; ctx.lineCap = "round";
    ctx.beginPath(); ctx.moveTo(-9, -1.4); ctx.quadraticCurveTo(-3, -4.6, 3.5, -4.1); ctx.stroke();
    ctx.fillStyle = "#0E6E7C";
    if (folded) {
      ellipse(ctx, -2.5, -1.2, 8, 2.3, 0.06);
    } else {
      var tipY = -1.5 - 12 * wing;
      ctx.beginPath();
      ctx.moveTo(3.5, -2.4);
      ctx.quadraticCurveTo(0, tipY * 0.7 - 1, -6.5, tipY);
      ctx.lineTo(-4, -0.8);
      ctx.closePath();
      ctx.fill();
    }
    ctx.restore();
  }

  function splash(x, y, big) {
    for (var i = 0; i < (big ? 3 : 1); i++) rings.push({ x: x, y: y, r: 2, max: (big ? 70 : 40) * birdScale, delay: i * 0.35, life: 0 });
    for (var k = 0; k < (big ? 11 : 5); k++) {
      drops.push({ x: x + rand(-4, 4), y: y, vx: rand(-40, 40), vy: rand(-150, -60) * (big ? 1 : 0.7), life: 0, max: rand(0.5, 0.8) });
    }
  }

  function startBird() {
    var dir = Math.random() < 0.5 ? 1 : -1;
    var waterH = RH - horizonY;
    if (Math.random() < 0.5) {
      var y0 = horizonY + waterH * rand(0.38, 0.5);
      bird = { mode: "dart", dir: dir, x: dir > 0 ? -60 : RW + 60, y0: y0, y: y0, v: RW / rand(1.5, 2.1), t: 0 };
    } else {
      /* na širokem zaslonu med besedilom in emblemom, sicer kjerkoli na sredini */
      var tx = RW >= 900 ? RW * rand(0.5, 0.6) : RW * rand(0.3, 0.7);
      bird = {
        mode: "dive", stage: "in", dir: dir, t: 0,
        sx: dir > 0 ? -60 : RW + 60, sy: horizonY - RH * rand(0.08, 0.14),
        tx: tx, hy: horizonY - RH * rand(0.04, 0.09), wy: horizonY + waterH * rand(0.22, 0.36),
        x: 0, y: 0, ang: 0
      };
      bird.x = bird.sx; bird.y = bird.sy;
    }
  }

  function updateBird(dt) {
    var b = bird;
    b.t += dt;
    if (b.mode === "dart") {
      b.x += b.dir * b.v * dt;
      b.y = b.y0 + Math.sin(b.t * 7) * 2.5;
      if (b.x < -80 || b.x > RW + 80) bird = null;
      return;
    }
    var e;
    if (b.stage === "in") {
      e = clamp(b.t / 1.5, 0, 1);
      var k = 1 - Math.pow(1 - e, 3);
      b.x = b.sx + (b.tx - b.sx) * k;
      b.y = b.sy + (b.hy - b.sy) * k + Math.sin(b.t * 6) * 2;
      if (e >= 1) { b.stage = "hover"; b.t = 0; }
    } else if (b.stage === "hover") {
      b.y = b.hy + Math.sin(b.t * 9) * 1.2;
      b.ang = Math.min(0.35, b.t * 0.6);
      if (b.t > 0.9) { b.stage = "plunge"; b.t = 0; b.px = b.x; b.py = b.y; }
    } else if (b.stage === "plunge") {
      e = clamp(b.t / 0.42, 0, 1);
      b.x = b.px + b.dir * 18 * e;
      b.y = b.py + (b.wy - b.py) * e * e;
      b.ang = 0.35 + 1.0 * e;
      if (e >= 1) { splash(b.x + b.dir * 14 * birdScale, b.wy, true); b.stage = "under"; b.t = 0; }
    } else if (b.stage === "under") {
      if (b.t > 0.95) {
        /* na širokem zaslonu odleti desno, stran od besedila */
        b.stage = "out"; b.t = 0; b.x += b.dir * 26; b.y = b.wy; b.ang = -0.5;
        if (RW >= 900) b.dir = 1;
        splash(b.x, b.wy, false);
      }
    } else if (b.stage === "out") {
      b.x += b.dir * (120 + b.t * 520) * dt;
      b.y -= Math.max(0, 70 - b.t * 90) * dt;
      b.ang = Math.min(0, -0.5 + b.t * 0.6);
      if (b.x < -80 || b.x > RW + 80) bird = null;
    }
  }

  function renderBird(ctx) {
    var b = bird;
    if (!b || b.stage === "under") return;
    var folded = b.stage === "plunge" || (b.mode === "dart" && Math.sin(b.t * 10) > 0.6);
    var wingHz = b.stage === "hover" ? 26 : 16;
    var wing = Math.sin(b.t * wingHz);
    var ang = b.ang || 0;
    drawBird(ctx, b.x, b.y, b.dir, ang, wing, folded, 1, false);
    /* odsev v vodi pod pticem */
    var surface = b.mode === "dart" ? b.y0 + 16 * birdScale : (b.stage === "out" ? b.wy : Math.max(b.y + 8, b.wy));
    if (b.y < surface) {
      var ry = 2 * surface - b.y;
      if (ry > horizonY) drawBird(ctx, b.x, ry, b.dir, -ang, wing, folded, 0.18, true);
    }
  }

  /* ── Risanje ── */
  function drawWater(ctx, t) {
    var still = reduced();
    ctx.lineCap = "round";
    for (var i = 0; i < streaks.length; i++) {
      var s = streaks[i];
      var x = still ? s.x : ((s.x + t * s.sp) % (RW + 80) + RW + 80) % (RW + 80) - 40;
      if (s.warm) x = s.x + (still ? 0 : Math.sin(t * 0.5 + s.ph) * (4 + s.d * 10));
      var y = s.y + (still ? 0 : Math.sin(t * 1.1 + s.ph) * (0.4 + s.d * 1.6));
      var a = s.a * (still ? 0.7 : 0.45 + 0.55 * Math.sin(t * (1.2 + s.d) + s.ph * 3));
      if (a <= 0.01) continue;
      ctx.globalAlpha = a;
      ctx.strokeStyle = s.warm ? "#FFC27A" : "#9FD9D8";
      ctx.lineWidth = 0.6 + s.d * 1.5;
      ctx.beginPath();
      ctx.moveTo(x - s.len / 2, y);
      ctx.lineTo(x + s.len / 2, y);
      ctx.stroke();
    }
    ctx.globalAlpha = 1;
  }

  function drawSplash(ctx, dt) {
    ctx.strokeStyle = "#CDEBEA";
    for (var i = rings.length - 1; i >= 0; i--) {
      var r = rings[i];
      r.life += dt;
      var p = (r.life - r.delay) / 2.2;
      if (p < 0) continue;
      if (p >= 1) { rings.splice(i, 1); continue; }
      var rad = 3 + r.max * (1 - Math.pow(1 - p, 2.2));
      ctx.globalAlpha = 0.55 * Math.pow(1 - p, 1.4);
      ctx.lineWidth = 1.2;
      ctx.beginPath();
      ctx.ellipse(r.x, r.y, rad, rad * 0.26, 0, 0, Math.PI * 2);
      ctx.stroke();
    }
    ctx.fillStyle = "#DDF1EF";
    for (var k = drops.length - 1; k >= 0; k--) {
      var d = drops[k];
      d.life += dt;
      d.vy += 420 * dt;
      d.x += d.vx * dt;
      d.y += d.vy * dt;
      if (d.life > d.max) { drops.splice(k, 1); continue; }
      ctx.globalAlpha = 0.8 * (1 - d.life / d.max);
      ctx.beginPath();
      ctx.arc(d.x, d.y, 1.3, 0, Math.PI * 2);
      ctx.fill();
    }
    ctx.globalAlpha = 1;
  }

  function applyParallax() {
    if (reduced()) return;
    var sy = Math.min(scrollY, hero.offsetHeight);
    if (sy === appliedScroll) return;
    appliedScroll = sy;
    for (var i = 0; i < layers.length; i++) {
      layers[i].el.style.transform = "translate3d(0," + (sy * layers[i].depth).toFixed(1) + "px,0)";
    }
  }

  function render(ts) {
    var still = reduced();
    var dt = lastTs ? Math.min(0.1, (ts - lastTs) / 1000) : 0;
    lastTs = ts;
    clock += dt;
    var t = clock;

    /* kresnice po strani */
    ffx.clearRect(0, 0, W, H);
    ffx.globalCompositeOperation = "lighter";
    for (var i = 0; i < pageFlies.length; i++) {
      var f = pageFlies[i];
      if (!still) stepFly(f, dt);
      var y = f.y - (still ? 0 : scrollY * f.depth);
      y = ((y % H) + H) % H;
      drawFly(ffx, f, f.x, y, t);
    }
    ffx.globalCompositeOperation = "source-over";
    ffx.globalAlpha = 1;

    /* prizor v heroju: samo ko je viden */
    if (scrollY < hero.offsetHeight + 40) {
      rvx.clearRect(0, 0, RW, RH);
      drawWater(rvx, t);
      if (!still) {
        if (!bird && clock > nextBirdAt) startBird();
        if (bird) {
          updateBird(dt);
          if (!bird) nextBirdAt = clock + rand(12, 20);
        }
        drawSplash(rvx, dt);
        renderBird(rvx);
      }
      rvx.globalCompositeOperation = "lighter";
      for (var j = 0; j < heroFlies.length; j++) {
        if (!still) stepFly(heroFlies[j], dt);
        drawFly(rvx, heroFlies[j], heroFlies[j].x, heroFlies[j].y, t + 3);
      }
      rvx.globalCompositeOperation = "source-over";
      rvx.globalAlpha = 1;
    }
  }

  function frame(ts) {
    raf = 0;
    if (document.hidden) return;
    applyParallax();
    if (reduced()) { render(ts); return; }
    /* ~40 sličic/s je dovolj za počasne kresnice; med letom vodomca polna hitrost */
    if (bird || rings.length || ts - lastDraw >= 24) { lastDraw = ts; render(ts); }
    raf = requestAnimationFrame(frame);
  }
  function kick() { if (!raf && !document.hidden) raf = requestAnimationFrame(frame); }

  var resizeT;
  measure();
  nextBirdAt = 3.5;
  window.addEventListener("scroll", function () { scrollY = window.scrollY || 0; if (reduced()) return; kick(); }, { passive: true });
  window.addEventListener("resize", function () {
    clearTimeout(resizeT);
    resizeT = setTimeout(function () { appliedScroll = -1; measure(); lastTs = 0; kick(); }, 150);
  }, { passive: true });
  document.addEventListener("visibilitychange", function () {
    if (document.hidden) { if (raf) { cancelAnimationFrame(raf); raf = 0; } }
    else { lastTs = 0; kick(); }
  });
  if (reducedMQ && reducedMQ.addEventListener) {
    reducedMQ.addEventListener("change", function () {
      bird = null; rings = []; drops = []; appliedScroll = -1; lastTs = 0;
      if (reduced()) layers.forEach(function (l) { l.el.style.transform = ""; });
      kick();
    });
  }
  kick();
})();
