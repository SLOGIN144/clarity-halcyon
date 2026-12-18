// Halcyon · Clarity – meni, zgodba, galerija, demo, telefoni ob drsenju
(function () {
  "use strict";

  var reduce = window.matchMedia("(prefers-reduced-motion: reduce)");

  /* ---------- Meni ---------- */
  var top = document.querySelector(".top");
  var menuBtn = document.querySelector(".menu-btn");
  var nav = document.getElementById("meni");
  var main = document.getElementById("vsebina");
  var foot = document.querySelector(".foot");

  function setMenu(open, returnFocus) {
    menuBtn.setAttribute("aria-expanded", String(open));
    menuBtn.querySelector(".menu-btn__label").textContent = open ? "Zapri" : "Meni";
    nav.classList.toggle("is-open", open);
    top.classList.toggle("menu-open", open);
    document.body.classList.toggle("menu-open", open);
    // ko je meni odprt, ostala stran ni dosegljiva s tipkovnico
    main.inert = open;
    foot.inert = open;
    if (open) {
      var first = nav.querySelector("a");
      if (first) first.focus();
    } else if (returnFocus) {
      menuBtn.focus();
    }
  }

  menuBtn.addEventListener("click", function () {
    setMenu(menuBtn.getAttribute("aria-expanded") !== "true", true);
  });
  nav.addEventListener("click", function (e) {
    if (e.target.closest("a") && nav.classList.contains("is-open")) setMenu(false, false);
  });
  document.addEventListener("keydown", function (e) {
    if (e.key === "Escape" && nav.classList.contains("is-open")) setMenu(false, true);
  });
  window.matchMedia("(min-width: 861px)").addEventListener("change", function (m) {
    if (m.matches) setMenu(false, false);
  });

  /* ---------- Drsenje: aktivni razdelek, telefoni, svit ---------- */
  var links = Array.prototype.slice.call(nav.querySelectorAll("a"));
  var sections = links.map(function (a) { return document.querySelector(a.getAttribute("href")); });
  var phones = document.querySelector(".phones");
  var river = document.querySelector(".river");
  var hero = document.getElementById("domov");
  var pw = 15;
  var active = -1;
  // Kjer brskalnik podpira scroll-driven animacije, telefone premika CSS
  // (na kompozitorju, gladko). JS jih premika samo kot rezerva.
  var cssScroll = !!(window.CSS && CSS.supports && CSS.supports("animation-timeline: scroll()"));
  // stabilna višina: na telefonu se innerHeight spreminja, ko se skrije
  // naslovna vrstica, kar bi telefone sunkovito premaknilo
  var motionH = window.innerHeight;
  var lastW = window.innerWidth;
  var coarse = window.matchMedia("(pointer: coarse)");

  function measure() {
    var cs = getComputedStyle(phones);
    pw = parseFloat(cs.getPropertyValue("--pwm")) || parseFloat(cs.getPropertyValue("--pw")) || 15;
    if (window.innerWidth !== lastW || !coarse.matches) {
      lastW = window.innerWidth;
      motionH = window.innerHeight;
    }
  }

  function update() {
    // najprej vsa branja
    var y = window.scrollY;
    var vh = window.innerHeight;
    var docH = document.documentElement.scrollHeight;
    var heroH = hero.offsetHeight;
    var line = vh * 0.35;
    var current = 0;
    for (var i = 0; i < sections.length; i++) {
      if (sections[i] && sections[i].getBoundingClientRect().top <= line) current = i;
    }
    if (vh + y >= docH - 4) current = sections.length - 1;

    // nato vsa pisanja
    top.classList.toggle("is-scrolled", y > 8);
    if (current !== active) {
      active = current;
      links.forEach(function (a, i) {
        a.classList.toggle("is-active", i === current);
        if (i === current) a.setAttribute("aria-current", "location");
        else a.removeAttribute("aria-current");
      });
    }

    if (reduce.matches) return;
    if (y > heroH) return; // hero ni več viden, nič za premikat
    if (!cssScroll) {
      var p = Math.min(Math.max(y / (motionH * 0.7), 0), 1);
      phones.style.setProperty("--spread", (p * pw * 3).toFixed(1) + "px");
      phones.style.setProperty("--lift", (p * pw * 2).toFixed(1) + "px");
    }
    river.style.setProperty("--dawn", (y / heroH).toFixed(3));
  }

  function resetMotion() {
    phones.style.removeProperty("--spread");
    phones.style.removeProperty("--lift");
    river.style.removeProperty("--dawn");
  }

  var ticking = false;
  function schedule() {
    if (ticking) return;
    ticking = true;
    requestAnimationFrame(function () { ticking = false; update(); });
  }
  window.addEventListener("scroll", schedule, { passive: true });
  window.addEventListener("resize", function () { measure(); schedule(); });
  reduce.addEventListener("change", function () {
    if (reduce.matches) resetMotion();
    schedule();
  });
  measure();
  update();

  /* ---------- Zgodba: Preberi več ---------- */
  var more = document.querySelector(".more");
  var full = document.getElementById("zgodba-cela");

  more.addEventListener("click", function () {
    var open = more.getAttribute("aria-expanded") !== "true";
    more.setAttribute("aria-expanded", String(open));
    more.querySelector(".more__label").textContent = open ? "Skrij zgodbo" : "Preberi več";
    full.hidden = !open;
    full.classList.toggle("is-open", open);
    if (!open) {
      var sec = document.getElementById("zgodba");
      if (sec.getBoundingClientRect().top < 0) sec.scrollIntoView({ behavior: reduce.matches ? "auto" : "smooth" });
    }
  });

  /* ---------- Galerija: povečava ---------- */
  var box = document.getElementById("povecava");
  var boxImg = box.querySelector(".lightbox__img");
  var boxCap = box.querySelector(".lightbox__cap");
  var opener = null;

  document.querySelectorAll(".shot__open").forEach(function (btn) {
    btn.addEventListener("click", function () {
      var img = btn.querySelector("img");
      var cap = btn.parentElement.querySelector("figcaption");
      boxImg.src = btn.getAttribute("data-full");
      boxImg.alt = img.alt;
      boxCap.textContent = cap ? cap.textContent : "";
      opener = btn;
      if (typeof box.showModal === "function") box.showModal();
      else window.open(btn.getAttribute("data-full"), "_blank");
    });
  });
  // klik na temno ozadje zapre povečavo
  box.addEventListener("click", function (e) {
    if (e.target === box) box.close();
  });
  box.addEventListener("close", function () {
    if (opener) opener.focus();
  });

  /* ---------- Demo: naloži se šele ob kliku ---------- */
  var startBtn = document.querySelector(".demo__btn");
  var frame = document.getElementById("demo-okno");

  startBtn.addEventListener("click", function () {
    var iframe = document.createElement("iframe");
    iframe.src = "demo/clarity.html";
    iframe.title = "Clarity demo: program iz 3. naloge v WebAssembly";
    frame.textContent = "";
    frame.appendChild(iframe);
    iframe.focus({ preventScroll: true });
  });

  /* ---------- Številke: enkrat preštejejo, ko so vidne ---------- */
  // V HTML so že končne vrednosti; brez JS ali z zmanjšanim gibanjem ostanejo take.
  var counters = Array.prototype.slice.call(document.querySelectorAll("[data-count]"));

  function countUp(el) {
    var end = parseInt(el.getAttribute("data-count"), 10);
    var t0 = null;
    var dur = 1100;
    function step(t) {
      if (t0 === null) t0 = t;
      var p = Math.min((t - t0) / dur, 1);
      var eased = 1 - Math.pow(1 - p, 3);
      el.textContent = String(Math.round(end * eased));
      if (p < 1) requestAnimationFrame(step);
    }
    requestAnimationFrame(step);
  }

  if (counters.length && "IntersectionObserver" in window && !reduce.matches) {
    var io = new IntersectionObserver(function (entries) {
      entries.forEach(function (en) {
        if (!en.isIntersecting) return;
        io.unobserve(en.target);
        countUp(en.target);
      });
    }, { threshold: 0.6 });
    counters.forEach(function (el) {
      // številke, ki so že na zaslonu, pustimo pri miru
      var r = el.getBoundingClientRect();
      if (r.top < window.innerHeight && r.bottom > 0) return;
      el.textContent = "0";
      io.observe(el);
    });
    reduce.addEventListener("change", function () {
      if (!reduce.matches) return;
      io.disconnect();
      counters.forEach(function (el) { el.textContent = el.getAttribute("data-count"); });
    });
  }
})();
