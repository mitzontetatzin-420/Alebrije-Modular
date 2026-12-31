const { contextBridge, ipcRenderer } = require('electron');
contextBridge.exposeInMainWorld('puente', { manos: b => ipcRenderer.send('manos', b), ajustes: () => ipcRenderer.send('ajustes') });
