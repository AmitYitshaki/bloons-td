// Minimal deck controller: scale the 1920x1080 stage to the window, keyboard navigation,
// on-screen previous / next buttons, slide number in the URL hash, F = fullscreen, N = speaker notes,
// and a small info card for any element with data-info (texts in info-en.js / info-he.js).
(function () {
  const stage = document.getElementById("stage");
  const slides = Array.from(document.querySelectorAll(".slide"));
  const notesPanel = document.getElementById("notesPanel");
  const previousButton = document.getElementById("previousSlide");
  const nextButton = document.getElementById("nextSlide");
  let current = 0;
  let scale = 1;

  // ---- Info cards: click an element with data-info to see a short description. ----
  const info = window.DECK_INFO || {};
  const infoCard = document.createElement("div");
  infoCard.className = "info-card";
  infoCard.hidden = true;
  stage.appendChild(infoCard);
  let infoOwner = null;

  function hideInfo() {
    infoCard.hidden = true;
    if (infoOwner) infoOwner.classList.remove("info-open");
    infoOwner = null;
  }

  function showInfo(element) {
    const entry = info[element.dataset.info];
    if (!entry) return;
    if (infoOwner === element) { hideInfo(); return; }
    hideInfo();
    const title = document.createElement("b");
    title.textContent = entry[0];
    const text = document.createElement("p");
    text.textContent = entry[1];
    infoCard.replaceChildren(title, text);
    infoCard.hidden = false;
    infoOwner = element;
    element.classList.add("info-open");

    // Place the card under the element (above it when there is no room), inside the 1920x1080 stage.
    const stageBox = stage.getBoundingClientRect();
    const box = element.getBoundingClientRect();
    const left = (box.left - stageBox.left) / scale;
    const top = (box.top - stageBox.top) / scale;
    const width = box.width / scale;
    const height = box.height / scale;
    const cardWidth = infoCard.offsetWidth;
    const cardHeight = infoCard.offsetHeight;
    const x = Math.max(24, Math.min(1920 - cardWidth - 24, left + width / 2 - cardWidth / 2));
    const below = top + height + 14;
    const y = below + cardHeight <= 1060 ? below : Math.max(24, top - cardHeight - 14);
    infoCard.style.left = x + "px";
    infoCard.style.top = y + "px";
  }

  document.addEventListener("click", (event) => {
    const element = event.target.closest("[data-info]");
    if (element && slides[current].contains(element)) showInfo(element);
    else if (!infoCard.contains(event.target)) hideInfo();
  });
  // Mark the elements that have a description, so the hover style shows they can be clicked.
  document.querySelectorAll("[data-info]").forEach((element) => {
    if (info[element.dataset.info]) element.classList.add("has-info");
  });

  // Core slides count as "n / total"; backup slides (data-backup) as "B1", "B2", ...; data-uncounted gets no number.
  const coreCount = slides.filter((slide) => !slide.hasAttribute("data-backup") && !slide.hasAttribute("data-uncounted")).length;
  let coreNumber = 0, backupNumber = 0;
  slides.forEach((slide) => {
    if (slide.hasAttribute("data-uncounted")) return;
    const counter = document.createElement("div");
    counter.className = "counter";
    counter.textContent = slide.hasAttribute("data-backup") ? "B" + (++backupNumber) : (++coreNumber) + " / " + coreCount;
    slide.appendChild(counter);
  });

  function fit() {
    // The info card lives inside the stage, so it scales with it and stays next to its element.
    scale = Math.min(window.innerWidth / 1920, window.innerHeight / 1080);
    stage.style.transform = "translate(-50%, -50%) scale(" + scale + ")";
  }

  function show(index) {
    current = Math.max(0, Math.min(slides.length - 1, index));
    hideInfo();
    slides.forEach((slide, i) => slide.classList.toggle("active", i === current));
    const notes = slides[current].querySelector(".notes");
    notesPanel.innerHTML = notes ? notes.innerHTML : "";
    document.title = slides[current].dataset.title || "Bloons TD — ECS";
    previousButton.hidden = current === 0;
    nextButton.hidden = current === slides.length - 1;
    if (location.hash !== "#" + (current + 1)) history.replaceState(null, "", "#" + (current + 1));
  }

  function fromHash() {
    const number = parseInt(location.hash.slice(1), 10);
    return Number.isFinite(number) ? number - 1 : 0;
  }

  document.addEventListener("keydown", (event) => {
    if (event.altKey || event.ctrlKey || event.metaKey) return;
    // In a right-to-left deck the left arrow moves forward, like the on-screen buttons.
    const forwardArrow = document.documentElement.dir === "rtl" ? "ArrowLeft" : "ArrowRight";
    const backArrow = forwardArrow === "ArrowLeft" ? "ArrowRight" : "ArrowLeft";
    switch (event.key) {
      case forwardArrow: case "ArrowDown": case "PageDown": case " ": case "Enter":
        show(current + 1); break;
      case backArrow: case "ArrowUp": case "PageUp": case "Backspace":
        show(current - 1); break;
      case "Home": show(0); break;
      case "End": show(slides.length - 1); break;
      case "f": case "F":
        if (document.fullscreenElement) document.exitFullscreen();
        else document.documentElement.requestFullscreen();
        break;
      case "n": case "N": notesPanel.classList.toggle("open"); break;
      case "Escape": hideInfo(); break;
      default: return;
    }
    event.preventDefault();
  });
  previousButton.addEventListener("click", () => { show(current - 1); previousButton.blur(); });
  nextButton.addEventListener("click", () => { show(current + 1); nextButton.blur(); });
  window.addEventListener("resize", fit);
  window.addEventListener("hashchange", () => show(fromHash()));

  fit();
  show(fromHash());
})();
