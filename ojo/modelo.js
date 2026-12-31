// Baja el modelo oficial de Google y revisa que sea exactamente el que se probó.
const fs = require('fs'), crypto = require('crypto');
const URL_ = 'https://storage.googleapis.com/mediapipe-models/hand_landmarker/hand_landmarker/float16/1/hand_landmarker.task';
const SHA = 'fbc2a30080c3c557093b5ddfc334698132eb341044ccee322ccf8bcf3607cde1';
const bien = b => crypto.createHash('sha256').update(b).digest('hex') === SHA;
(async () => {
  if (fs.existsSync('hand_landmarker.task') && bien(fs.readFileSync('hand_landmarker.task'))) return console.log('modelo listo');
  const r = await fetch(URL_); if (!r.ok) throw new Error('no se pudo bajar el modelo: ' + r.status);
  const b = Buffer.from(await r.arrayBuffer()); if (!bien(b)) throw new Error('el modelo bajado no es el esperado');
  fs.writeFileSync('hand_landmarker.task', b); console.log('modelo bajado y verificado');
})().catch(e => { console.error(e.message); process.exit(1); });
