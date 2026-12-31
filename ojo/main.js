const { app, BrowserWindow, ipcMain, protocol, session, systemPreferences, shell } = require('electron');
const dgram = require('dgram'), path = require('path'), fs = require('fs');
const PUERTOS = [9101, 9102, 9103, 9104, 9105, 9106, 9107, 9108], LATIDO = 9100, CASA = '127.0.0.1';
const dePlugin = process.argv.includes('--desde-plugin'), probando = !!process.env.OJO_PRUEBA;
app.commandLine.appendSwitch('disable-component-update');
app.commandLine.appendSwitch('disable-renderer-backgrounding');
app.commandLine.appendSwitch('disable-backgrounding-occluded-windows');
app.commandLine.appendSwitch('disable-features', 'CalculateNativeWinOcclusion');
protocol.registerSchemesAsPrivileged([{ scheme: 'ojo', privileges: { standard: true, secure: true, supportFetchAPI: true, corsEnabled: true, stream: true } }]);
if (!app.requestSingleInstanceLock()) app.quit();
let ventana, ultimoLatido = Date.now(), visto = false;
const TIPOS = { '.html': 'text/html; charset=utf-8', '.js': 'text/javascript', '.mjs': 'text/javascript', '.wasm': 'application/wasm', '.task': 'application/octet-stream' };
const salida = dgram.createSocket('udp4');
function escucha() {
  const s = dgram.createSocket('udp4');
  s.on('message', m => { if (m.toString() === 'hiperhilo') { ultimoLatido = Date.now(); visto = true; } });
  s.on('error', () => s.close());
  s.bind(LATIDO, CASA);
  // Si ningun Hiperhilo lo pide durante 12 segundos, se cierra solo
  setInterval(() => { if ((visto || dePlugin) && Date.now() - ultimoLatido > (probando ? 45000 : 12000)) app.quit(); }, 1000);
}
app.on('second-instance', () => { if (ventana) { if (ventana.isMinimized()) ventana.restore(); ventana.show(); } });
app.on('window-all-closed', () => app.quit());
app.whenReady().then(async () => {
  const raiz = __dirname;
  protocol.handle('ojo', async q => {
    const f = path.normalize(path.join(raiz, decodeURIComponent(new URL(q.url).pathname)));
    if (!f.startsWith(raiz + path.sep)) return new Response('no', { status: 403 });
    try { return new Response(await fs.promises.readFile(f), { headers: { 'content-type': TIPOS[path.extname(f)] || 'application/octet-stream' } }); } catch { return new Response('no', { status: 404 }); }
  });
  // Solo la camara, y solo para esta app
  session.defaultSession.setPermissionRequestHandler((w, p, si, d) => si(p === 'media' && w.getURL().startsWith('ojo://') && !(d.mediaTypes || []).includes('audio')));
  session.defaultSession.setPermissionCheckHandler((w, p, o) => p === 'media' && String(o).startsWith('ojo://'));
  let permiso = true;
  if (process.platform === 'darwin' && !probando) permiso = await systemPreferences.askForMediaAccess('camera');
  escucha();
  ventana = new BrowserWindow({ width: 420, height: 400, minWidth: 320, minHeight: 300, title: 'Hiperhilo Ojo', backgroundColor: '#050709', autoHideMenuBar: true, show: false, webPreferences: { preload: path.join(raiz, 'preload.js'), backgroundThrottling: false, contextIsolation: true, nodeIntegration: false } });
  ventana.webContents.setWindowOpenHandler(() => ({ action: 'deny' }));
  ventana.once('ready-to-show', () => dePlugin ? ventana.showInactive() : ventana.show());
  if (probando) ventana.webContents.on('console-message', e => console.log(e.message));
  ventana.loadURL('ojo://app/ojo.html' + (permiso ? '' : '?sinpermiso'));
});
ipcMain.on('manos', (e, b) => { const m = Buffer.from(b); for (const p of PUERTOS) salida.send(m, p, CASA, () => {}); });
ipcMain.on('ajustes', () => shell.openExternal(process.platform === 'darwin' ? 'x-apple.systempreferences:com.apple.preference.security?Privacy_Camera' : 'ms-settings:privacy-webcam'));
