"use strict";

const characters = [
  { key: "alpina", name: "Альпина", x: 285, height: 240 },
  { key: "mari", name: "Мари", x: 724, height: 230 },
  { key: "hoshi", name: "Хоши", x: 1163, height: 210 },
];
const variants = window.spriteVariants;
const initialVariant = 6;
const baseline = 1014;
const form = document.getElementById("variants");
const canvas = document.getElementById("lineup");
const context = canvas.getContext("2d");
const combination = document.getElementById("combination");
const feedback = document.getElementById("feedback");
const copyButton = document.getElementById("copy");
const downloadButton = document.getElementById("download");
const images = new Map();
const currentLabels = new Map();
let selection = selectionFromHash();
let renderVersion = 0;

function formatId(id) {
  return String(id).padStart(2, "0");
}

function selectionFromHash() {
  const params = new URLSearchParams(location.hash.slice(1));
  return Object.fromEntries(characters.map(({ key }) => {
    const id = Number(params.get(key));
    const valid = Number.isInteger(id) && id >= 1 && id <= variants.length;
    return [key, valid ? id : initialVariant];
  }));
}

function currentVariant(key) {
  return variants[selection[key] - 1];
}

function buildControls() {
  for (const { key, name } of characters) {
    const field = document.createElement("fieldset");
    field.className = "character";
    field.dataset.character = key;
    const legend = document.createElement("legend");
    legend.textContent = name;
    const current = document.createElement("span");
    current.className = "current";
    currentLabels.set(key, current);
    const choices = document.createElement("div");
    choices.className = "choices";
    for (const variant of variants) {
      const label = document.createElement("label");
      label.className = "choice";
      label.title = variant.label;
      const input = document.createElement("input");
      input.type = "radio";
      input.name = key;
      input.value = variant.id;
      input.setAttribute("aria-label", `${formatId(variant.id)} — ${variant.label}`);
      const number = document.createElement("span");
      number.textContent = formatId(variant.id);
      label.append(input, number);
      choices.append(label);
    }
    field.append(legend, current, choices);
    form.append(field);
  }
}

function loadImage(source) {
  if (!images.has(source)) {
    const loading = new Promise((resolve, reject) => {
      const image = new Image();
      image.onload = () => resolve(image);
      image.onerror = () => {
        images.delete(source);
        reject(new Error(`Не удалось загрузить ${source}`));
      };
      image.src = source;
    });
    images.set(source, loading);
  }
  return images.get(source);
}

function drawStage() {
  context.fillStyle = "#e6ded4";
  context.fillRect(0, 0, canvas.width, canvas.height);
  context.fillStyle = "#d4c4b5";
  context.fillRect(0, baseline, canvas.width, canvas.height - baseline);
  context.fillStyle = "#b3a092";
  context.fillRect(0, baseline, canvas.width, 2);
  context.fillStyle = "#e0d6ca";
  for (const { height } of characters) {
    context.fillRect(0, baseline - Math.round(height * 3.8), canvas.width, 2);
  }
}

function drawSelected(frames) {
  drawStage();
  context.imageSmoothingEnabled = false;
  for (const { character, image, sprite, id } of frames) {
    context.drawImage(image, character.x - sprite.anchor, baseline - sprite.height, sprite.width, sprite.height);
    context.fillStyle = "#3e302e";
    context.font = "600 27px system-ui, sans-serif";
    context.textAlign = "center";
    context.fillText(`${character.name} · ${formatId(id)}`, character.x, baseline + 47);
  }
}

async function update() {
  const version = ++renderVersion;
  feedback.textContent = "";
  for (const { key } of characters) {
    const variant = currentVariant(key);
    form.elements[key].value = String(variant.id);
    currentLabels.get(key).textContent = `${formatId(variant.id)} · ${variant.label}`;
  }
  combination.textContent = characters.map(({ key, name }) => `${name} ${formatId(selection[key])}`).join(" · ");
  canvas.setAttribute("aria-label", `${combination.textContent}. Фигуры в полный рост на общей линии пола.`);
  canvas.setAttribute("aria-busy", "true");
  downloadButton.disabled = true;
  try {
    const frames = await Promise.all(characters.map(async (character) => {
      const { id, sprites } = currentVariant(character.key);
      const sprite = sprites[character.key];
      return { character, id, sprite, image: await loadImage(sprite.src) };
    }));
    if (renderVersion !== version) return;
    drawSelected(frames);
    downloadButton.disabled = false;
  } catch {
    if (renderVersion !== version) return;
    drawStage();
    feedback.textContent = "Спрайт не загрузился. Выбери вариант ещё раз.";
  } finally {
    if (renderVersion === version) canvas.setAttribute("aria-busy", "false");
  }
}

function recordSelection() {
  const hash = new URLSearchParams(selection).toString();
  try {
    history.replaceState(null, "", `#${hash}`);
  } catch {
    location.hash = hash;
  }
}

async function copyCombination() {
  const text = characters.map(({ key, name }) => {
    const variant = currentVariant(key);
    return `${name} — ${formatId(variant.id)} (${variant.label.toLowerCase()})`;
  }).join("\n");
  try {
    if (!navigator.clipboard) throw new Error("Буфер обмена недоступен");
    await navigator.clipboard.writeText(text);
  } catch {
    const field = document.createElement("textarea");
    field.value = text;
    field.style.position = "fixed";
    field.style.opacity = "0";
    field.readOnly = true;
    document.body.append(field);
    field.select();
    let copied = false;
    try {
      copied = document.execCommand("copy");
    } finally {
      field.remove();
      copyButton.focus();
    }
    if (!copied) {
      feedback.textContent = "Выдели строку комбинации и скопируй её вручную.";
      return;
    }
  }
  feedback.textContent = "Комбинация скопирована. Вставь её в чат.";
}

function downloadLineup() {
  const ids = characters.map(({ key }) => formatId(selection[key])).join("-");
  canvas.toBlob((blob) => {
    if (!blob) {
      feedback.textContent = "Не удалось сохранить PNG.";
      return;
    }
    const url = URL.createObjectURL(blob);
    const link = document.createElement("a");
    link.href = url;
    link.download = `locked-${ids}.png`;
    link.click();
    window.setTimeout(() => URL.revokeObjectURL(url), 1000);
  }, "image/png");
}

buildControls();
drawStage();
form.addEventListener("change", (event) => {
  const { name, value } = event.target;
  selection[name] = Number(value);
  recordSelection();
  update();
});
window.addEventListener("hashchange", () => {
  selection = selectionFromHash();
  update();
});
copyButton.addEventListener("click", copyCombination);
downloadButton.addEventListener("click", downloadLineup);
update();
