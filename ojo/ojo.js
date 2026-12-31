import { FilesetResolver, HandLandmarker } from './node_modules/@mediapipe/tasks-vision/vision_bundle.mjs';
const $ = id => document.getElementById(id), clamp = (v, a = 0, b = 1) => Math.min(b, Math.max(a, v));
const guarda = (k, v) => { try { localStorage.setItem(k, v); } catch {} }, trae = k => { try { return localStorage.getItem(k); } catch { return null; } };
const di = t => { if ($('estado').textContent !== t) $('estado').textContent = t; };

/* ---- Medidas (igual que en el prototipo) ---- */
class Suave { constructor(min, beta) { this.min = min; this.beta = beta; this.x = null; this.dx = 0; this.t = 0; }
  paso(x, t) { if (this.x === null || t - this.t > .5) { this.x = x; this.dx = 0; this.t = t; return x; } const dt = Math.max(.001, t - this.t); this.t = t; const a = f => 1 / (1 + 1 / (2 * Math.PI * f * dt)); this.dx += a(1) * ((x - this.x) / dt - this.dx); this.x += a(this.min + this.beta * Math.abs(this.dx)) * (x - this.x); return this.x; } }
const d3 = (a, b) => Math.hypot(a.x - b.x, a.y - b.y, a.z - b.z);
const palma3 = w => Math.max(1e-4, d3(w[0], w[9]), d3(w[5], w[17]) * 1.2);
const palma2 = (p, asp) => { const d = (a, b) => Math.hypot((p[a].x - p[b].x) * asp, p[a].y - p[b].y); return Math.max(.01, d(0, 9), d(5, 17) * 1.2); };
const apertura = w => [8, 12, 16, 20].reduce((s, i) => s + d3(w[i], w[0]), 0) / 4 / palma3(w);
function dedos(w) {
  const r = [clamp((d3(w[4], w[17]) / palma3(w) - .85) / .45)];
  for (const b of [5, 9, 13, 17]) { const u = w[b], v = w[b + 1], z = w[b + 2], a = [u.x - v.x, u.y - v.y, u.z - v.z], c = [z.x - v.x, z.y - v.y, z.z - v.z]; r.push(clamp((Math.acos(clamp((a[0] * c[0] + a[1] * c[1] + a[2] * c[2]) / (Math.hypot(...a) * Math.hypot(...c) + 1e-9), -1, 1)) * 57.3 - 80) / 80)); }
  return r;
}
function forma(p, w, asp) { const m = palma3(w), x = (p[9].x - p[0].x) * asp, y = p[9].y - p[0].y, n = Math.hypot(x, y) || 1; return [...dedos(w), d3(w[4], w[8]) / m * .8, d3(w[8], w[12]) / m, d3(w[12], w[16]) / m, x / n * .5, y / n * .5]; }

/* ---- Cada mano conserva su lado aunque se crucen ---- */
const rastro = [null, null], lisos = [[], []]; let voltea = trae('voltea') === '1';
function repartir(l, t) {
  const costo = (h, k) => { const a = rastro[k], mal = h.lado === k ? 0 : 1; return a && t - a.t < .4 ? Math.hypot(h.x - a.x, h.y - a.y) + mal * .05 : .15 + mal * .3; };
  if (l.length === 2 && Math.hypot(l[0].x - l[1].x, l[0].y - l[1].y) < .035) l.pop();
  const [a, b] = l; if (!a) return;
  if (b) { const recto = costo(a, 0) + costo(b, 1) <= costo(a, 1) + costo(b, 0); a.k = recto ? 0 : 1; b.k = 1 - a.k; } else a.k = costo(a, 0) <= costo(a, 1) ? 0 : 1;
  let corrige = false; for (const h of l) { const v = clamp((rastro[h.k]?.v || 0) + (h.lado === h.k ? -2 : 1), 0, 20); rastro[h.k] = { x: h.x, y: h.y, t, v }; if (v > 14) corrige = true; } if (corrige) rastro[0] = rastro[1] = null;
}
function alisar(k, p, w, t) { const L = lisos[k], s = (i, v, m, b) => (L[i] ??= new Suave(m, b)).paso(v, t); return [p.map((q, i) => ({ x: s(i * 5, q.x, 2, 9), y: s(i * 5 + 1, q.y, 2, 9) })), w.map((q, i) => ({ x: s(i * 5 + 2, q.x, 2.5, 25), y: s(i * 5 + 3, q.y, 2.5, 25), z: s(i * 5 + 4, q.z, 1.5, 15) }))]; }

/* ---- Paquete: marca, proporcion, fps, tiempo y 57 numeros por mano (derecha, izquierda) ---- */
const paq = new Float32Array(4 + 57 * 2); let fps = 0, dibujo = [];
function procesa(res, asp, t) {
  const L = res.landmarks.map((p, i) => { const l = res.handedness?.[i] || res.handednesses?.[i], k = l?.[0]?.categoryName === 'Left' ? 0 : 1; return { p, w: res.worldLandmarks[i], x: p[9].x, y: p[9].y, lado: voltea ? 1 - k : k }; });
  // Se queda con las dos manos mas grandes. Una nueva tiene que medir al menos la mitad que la mayor: asi no se cuela el publico
  for (const h of L) h.tam = palma2(h.p, asp); L.sort((a, b) => b.tam - a.tam); const mayor = L[0]?.tam || 0;
  for (let i = L.length - 1; i > 0; --i) { const h = L[i], ya = rastro.some(r => r && t - r.t < .4 && Math.hypot(r.x - h.x, r.y - h.y) < .12); if (i > 1 || h.tam < mayor * (ya ? .3 : .5)) L.splice(i, 1); }
  repartir(L, t); paq.fill(0); paq[0] = 7301; paq[1] = asp; paq[2] = fps; paq[3] = t; dibujo = [];
  for (const h of L) { const [p, w] = alisar(h.k, h.p, h.w, t), o = 4 + 57 * h.k; paq[o] = 1; p.forEach((q, i) => { paq[o + 1 + i * 2] = q.x; paq[o + 2 + i * 2] = q.y; }); paq.set(forma(p, w, asp), o + 43); paq[o + 53] = apertura(w); paq[o + 54] = palma2(p, asp); paq[o + 55] = Math.atan2((p[9].x - p[0].x) * asp, p[0].y - p[9].y); paq[o + 56] = h.p[9].y; dibujo.push({ k: h.k, p }); }
  puente.manos(paq.buffer.slice(0));
}

/* ---- Camara: se lee cuadro por cuadro, aunque la ventana este tapada o minimizada ---- */
let crea, modo = '', fallas = 0, cambiando = false;
let flujo = null, turno = 0, detector, cuadros = 0, ultimoMs = 0; const cv = $('c'), cx = cv.getContext('2d');
const HUESOS = [[0,1],[1,2],[2,3],[3,4],[0,5],[5,6],[6,7],[7,8],[5,9],[9,10],[10,11],[11,12],[9,13],[13,14],[14,15],[15,16],[13,17],[17,18],[18,19],[19,20],[0,17]];
function pinta(img, w, h) {
  const W = cv.width = cv.clientWidth, H = cv.height = cv.clientHeight, e = Math.max(W / w, H / h), a = w * e, b = h * e, ox = (W - a) / 2, oy = (H - b) / 2;
  cx.save(); cx.translate(W, 0); cx.scale(-1, 1); cx.drawImage(img, ox, oy, a, b); cx.lineWidth = 4; cx.lineCap = 'round';
  for (const { k, p } of dibujo) { cx.strokeStyle = k ? '#3d8bff' : '#ff4a1c'; cx.beginPath(); for (const [i, j] of HUESOS) { cx.moveTo(ox + p[i].x * a, oy + p[i].y * b); cx.lineTo(ox + p[j].x * a, oy + p[j].y * b); } cx.stroke(); } cx.restore();
}
// Si la tarjeta de video falla seguido, se pasa al procesador; si tampoco, se avisa
async function rescate() {
  if (++fallas < 8 || cambiando) return; cambiando = true;
  if (modo === 'GPU') { console.log('cambio a CPU'); try { const d = await crea('CPU'); detector = d; modo = 'CPU'; fallas = 0; } catch (e) { console.log('CPU', e.message); modo = 'nada'; } } else modo = 'nada';
  if (modo === 'nada') di('Esta computadora no me deja usar sus gráficos. Reiníciala y vuelve a prender el Ojo.'); cambiando = false;
}
async function abre(id) {
  const yo = ++turno; flujo?.getTracks().forEach(t => t.stop());
  const video = { width: { ideal: 1280 }, height: { ideal: 720 }, frameRate: { ideal: 60 } }; if (id) video.deviceId = { exact: id };
  flujo = await navigator.mediaDevices.getUserMedia({ video }); const pista = flujo.getVideoTracks()[0]; pista.onended = () => { if (yo === turno) di('Se desconectó la cámara. Conéctala o elige otra.'); };
  await lista(pista.getSettings().deviceId); const lector = new MediaStreamTrackProcessor({ track: pista, maxBufferSize: 1 }).readable.getReader();
  (async () => { let n = 0; while (yo === turno) { const { value: f, done } = await lector.read(); if (done || !f) break; try { const w = f.displayWidth, h = f.displayHeight, ms = Math.max(ultimoMs + 1, performance.now()); ultimoMs = ms; const im = await createImageBitmap(f); procesa(detector.detectForVideo(im, ms), w / h, ms / 1000); ++cuadros; fallas = 0; if (++n % 2 === 0 && document.visibilityState === 'visible') pinta(im, w, h); im.close(); } catch (e) { console.log('error', e.message); rescate(); } finally { f.close(); } } lector.cancel().catch(() => {}); })();
}
async function lista(actual) { const l = (await navigator.mediaDevices.enumerateDevices()).filter(d => d.kind === 'videoinput'); $('camara').replaceChildren(...l.map((d, i) => new Option(d.label || `Cámara ${i + 1}`, d.deviceId, false, d.deviceId === actual))); return l; }
function falla(e) { const p = e.name === 'NotAllowedError'; $('ajustes').hidden = !p; di(p ? 'Falta el permiso de cámara. Actívalo, cierra esta ventana y vuelve a prender el Ojo.' : e.name === 'NotFoundError' ? 'No encontré ninguna cámara conectada.' : e.name === 'NotReadableError' ? 'Otra app está usando la cámara. Ciérrala o elige otra.' : 'No pude abrir la cámara: ' + e.message); }
$('camara').onchange = async e => { guarda('camara', e.target.selectedOptions[0].text); try { await abre(e.target.value); } catch (x) { falla(x); } };
$('voltear').classList.toggle('on', voltea); $('voltear').onclick = e => { voltea = !voltea; guarda('voltea', voltea ? '1' : '0'); rastro[0] = rastro[1] = null; e.target.classList.toggle('on', voltea); }; $('ajustes').onclick = () => puente.ajustes();
navigator.mediaDevices.addEventListener('devicechange', () => lista(flujo?.getVideoTracks()[0]?.getSettings().deviceId).catch(() => {}));
let t0 = performance.now(); setInterval(() => { const a = performance.now(); fps = cuadros * 1000 / (a - t0); cuadros = 0; t0 = a; if (fps > 0) { di(`${Math.round(fps)} lecturas por segundo · ${dibujo.length === 2 ? 'dos manos' : dibujo.length ? 'una mano' : 'sin manos'}${fps < 22 ? ' · pon más luz de frente' : ''}`); console.log('fps', fps.toFixed(1), 'manos', dibujo.length); } }, 1000);
(async () => {
  try {
    di('Cargando el detector...'); const w = await FilesetResolver.forVisionTasks('./node_modules/@mediapipe/tasks-vision/wasm');
    crea = delegate => HandLandmarker.createFromOptions(w, { baseOptions: { modelAssetPath: './hand_landmarker.task', delegate }, runningMode: 'VIDEO', numHands: 4, minHandDetectionConfidence: .6, minHandPresenceConfidence: .6, minTrackingConfidence: .6 });
    try { detector = await crea('GPU'); modo = 'GPU'; } catch { detector = await crea('CPU'); modo = 'CPU'; } console.log('detector listo', modo);
    if (location.search === '?sinpermiso') throw new DOMException('', 'NotAllowedError');
    await abre(); const q = trae('camara'), l = await lista(flujo.getVideoTracks()[0].getSettings().deviceId), d = l.find(x => x.label && x.label === q); if (d && d.deviceId !== flujo.getVideoTracks()[0].getSettings().deviceId) await abre(d.deviceId).catch(() => abre());
  } catch (e) { console.log('fallo', e.name, e.message); falla(e); }
})();
