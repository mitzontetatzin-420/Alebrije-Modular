# Icpatl, by Natural Waves
Instrumento de cuerdas invisibles: se toca con las manos frente a la cámara, o con MIDI. VST3, AU y programa suelto. *Icpatl* es "hilo" en náhuatl (nombre provisional).

- `Source/motor`: sonido y gestos, sin JUCE. `Source/ui`: pantalla. `ojo`: app que lee la cámara (Electron y MediaPipe).
- **El Ojo** manda medidas por UDP a `127.0.0.1:9101-9108`; el plugin manda un latido a `9100`. Sin latido por 12 s, se cierra. Ningún video sale de la computadora.
- **Pruebas:** `cmake -S . -B build && cmake --build build && ctest --test-dir build`
- **Ojo:** `cd ojo && npm ci && node modelo.js && npm start`
- **Instaladores:** los arma GitHub Actions (`.github/workflows/build.yml`).
