// Arma la app para esta plataforma en ojo/salida
const { packager } = require('@electron/packager');
const mac = process.platform === 'darwin';
packager({ dir: __dirname, out: __dirname + '/salida', overwrite: true, asar: false, platform: process.platform, arch: mac ? 'universal' : 'x64', name: 'Hiperhilo Ojo', appBundleId: 'mx.naturalwaves.hiperhilo.ojo', appVersion: '0.1.0', prune: true,
  ignore: [/^\/salida/, /^\/modelo\.js$/, /^\/empaca\.js$/, /\.map$/, /vision_bundle\.cjs$/],
  extendInfo: { NSCameraUsageDescription: 'Hiperhilo usa la camara para leer el movimiento de tus manos y convertirlo en sonido. El video no sale de tu computadora.' },
  win32metadata: { CompanyName: 'Natural Waves', FileDescription: 'Hiperhilo Ojo' } }).then(r => console.log(r.join('\n'))).catch(e => { console.error(e); process.exit(1); });
