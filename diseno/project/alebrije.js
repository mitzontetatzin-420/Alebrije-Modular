// Datos y geometría compartidos por las tres pantallas de Alebrije Modular.
(function () {
  const C = { noche: '#24102F', hueco: '#160A1E', rosa: '#C4145F', naranja: '#F58220', turq: '#12A5A0', sol: '#FFC21A', verde: '#1F7A3F', morado: '#5B2E9E', hilo: '#FFF6E6' };
  const greca = () => { let d = 'M-10 84'; for (let x = 6; x <= 1606; x += 16) d += `L${x} ${(x - 6) % 32 ? 84 : 66}`; return d; };
  const melena = Array.from({ length: 30 }, (_, i) => { const g = i * 12, w = i % 2 ? 24 : 30, h = i % 2 ? 322 : 296; return { t: `translate(800 690) rotate(${g}) scale(.98 1)`, d: `M${-w} -150C${-w - 8} ${-h + 60} ${-w * 0.5} ${-h + 14} 0 ${-h}C${w * 0.5} ${-h + 14} ${w + 8} ${-h + 60} ${w} -150Z`, r: `M0 -160V${-h + 22}`, c: [C.turq, C.sol, C.morado, C.naranja, C.verde, C.rosa][i % 6], h: i % 6 === 1 ? C.rosa : C.hilo }; });
  const V0 = {};
  const perilla = (id, x, y, d, label, v, hilo, fg) => { V0[id] = v; return { id, x, y, d, label, hilo: hilo || C.hilo, fg: fg || C.hilo }; };
  const ver = (k, v) => {
    const a = v * 270;
    return { ...k, aria: k.label || k.id, box: `left:${k.x - k.d / 2}px;top:${k.y - k.d / 2}px;width:${k.d}px;height:${k.d}px;background:repeating-conic-gradient(rgba(0,0,0,.34) 0 2.5deg,transparent 2.5deg 7deg),conic-gradient(from 225deg,${k.hilo} 0 ${a}deg,rgba(0,0,0,.45) ${a}deg 270deg,rgba(0,0,0,.18) 270deg)`,
      disco: `inset:${Math.round(k.d * 0.16)}px;transform:rotate(${a - 135}deg)`, raya: `height:${Math.round(k.d * 0.22)}px;width:${k.d > 80 ? 7 : k.d > 48 ? 5 : 4}px;background:${k.hilo}`, lab: `left:${k.x - 60}px;top:${k.y + k.d / 2 + 2}px;color:${k.fg}` };
  };
  const jack = (id, x, y, sale, label, fg, onda) => ({ id, x, y, sale, label, onda, aria: (sale ? 'Salida ' : 'Entrada ') + id, box: `left:${x - 11}px;top:${y - 11}px;border-color:${sale ? C.sol : C.hilo};border-style:${sale ? 'solid' : 'dashed'};${sale ? 'box-shadow:0 0 0 2px #160A1E' : ''}`, lab: `left:${x - 40}px;top:${y + 12}px;color:${fg || C.hilo}`, glifo: `left:${x - 9}px;top:${y + 13}px;color:${fg || C.hilo}` });
  const ondas = { sierra: 'M1 10L15 2V10', tri: 'M1 10L8 2L15 10', cuad: 'M1 10V2H8V10H15V2', seno: 'M1 6C4 -1 6 -1 8 6S12 13 15 6' };
  const panel = (id, nombre, x, y, w, h, bg, fg, orilla) => ({ id, nombre, box: `left:${x}px;top:${y}px;width:${w}px;height:${h}px;background-color:${bg};color:${fg}`, letra: w < 100 ? 'font-size:15px;left:12px' : '', orilla: `border-color:${orilla || fg}` });
  const barra = (id, x, y, h, v, hilo) => { V0[id] = v; return { id, x, y, h, hilo }; };
  const verBarra = (b, v) => { const n = Math.max(4, v * b.h); return { ...b, aria: b.id, box: `left:${b.x - 6}px;top:${b.y}px;height:${b.h}px`, lleno: `height:${n}px;background:repeating-linear-gradient(0deg,rgba(0,0,0,.36) 0 1.5px,transparent 1.5px 4px),${b.hilo}`, tope: `bottom:${n - 4}px` }; };
  const cable = (a, b) => { const dx = b.x - a.x, dist = Math.hypot(dx, b.y - a.y), s = 24 + dist * 0.13, t = (y) => Math.min(y + s, 996); return `M${a.x} ${a.y}C${a.x + dx * 0.12} ${t(a.y)} ${b.x - dx * 0.12} ${t(b.y)} ${b.x} ${b.y}`; };
  const flor = [0, 36, 72, 108, 144, 180, 216, 252, 288, 324].map((r) => ({ t: `rotate(${r})` }));
  window.AlebrijeDatos = { C, greca, melena, perilla, ver, jack, ondas, panel, barra, verBarra, cable, flor, V0 };
})();
