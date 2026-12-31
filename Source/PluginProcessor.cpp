#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace icp; using juce::ParameterID;
enum { X_EA, X_EB, X_RAIZ, X_ESC, X_OCT, X_ACO, X_MIDI, X_EST, X_VVIB, X_VTRE, X_ECO, X_HIL, X_DED, X_GOL };
static const char* IDX[14] = {"estilo_a", "estilo_b", "raiz", "escala", "octava", "acomodo", "midi", "estira", "vel_vibrato", "vel_tremolo", "eco", "usa_hilos", "usa_dedos", "usa_golpe"};
static juce::AudioProcessorValueTreeState::ParameterLayout diseno() {
  juce::AudioProcessorValueTreeState::ParameterLayout l; auto pct = juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return juce::String(juce::roundToInt(v * 100)) + " %"; });
  juce::StringArray es, ec; for (auto& e : ESTILOS) es.add(e.nombre); for (auto* e : ESCALAS) ec.add(u8(e));
  l.add(std::make_unique<juce::AudioParameterChoice>(ParameterID("estilo_a", 1), "Estilo A", es, 0), std::make_unique<juce::AudioParameterChoice>(ParameterID("estilo_b", 1), "Estilo B", es, 2));
  for (auto& p : PERILLAS) l.add(std::make_unique<juce::AudioParameterFloat>(ParameterID(p.id, 1), u8(p.nombre), juce::NormalisableRange<float>(0, 1), p.def, pct));
  l.add(std::make_unique<juce::AudioParameterChoice>(ParameterID("raiz", 1), u8("Raíz"), juce::StringArray{"Do", "Do#", "Re", "Re#", "Mi", "Fa", "Fa#", "Sol", "Sol#", "La", "La#", "Si"}, 2), std::make_unique<juce::AudioParameterChoice>(ParameterID("escala", 1), "Escala", ec, 0), std::make_unique<juce::AudioParameterInt>(ParameterID("octava", 1), "Octava", -2, 2, 0),
    std::make_unique<juce::AudioParameterChoice>(ParameterID("acomodo", 1), "Hilos afinados en", juce::StringArray{"Acorde abierto", "Escala corrida"}, 0), std::make_unique<juce::AudioParameterChoice>(ParameterID("midi", 1), "El teclado", juce::StringArray{"Toca notas", "Afina los hilos"}, 0), std::make_unique<juce::AudioParameterInt>(ParameterID("estira", 1), "Estirar sube (semitonos)", -12, 12, 2),
    std::make_unique<juce::AudioParameterFloat>(ParameterID("vel_vibrato", 1), "Velocidad de vibrato", juce::NormalisableRange<float>(.5f, 12), 5.6f), std::make_unique<juce::AudioParameterFloat>(ParameterID("vel_tremolo", 1), u8("Velocidad de trémolo"), juce::NormalisableRange<float>(.5f, 20), 6.f),
    std::make_unique<juce::AudioParameterChoice>(ParameterID("eco", 1), "Tiempo del delay", juce::StringArray{"1/16", "1/8", "1/8 con puntillo", "1/4", "1/4 con puntillo", "1/2"}, 2),
    std::make_unique<juce::AudioParameterBool>(ParameterID("usa_hilos", 1), "Juntar las manos = hilos", true), std::make_unique<juce::AudioParameterBool>(ParameterID("usa_dedos", 1), "Dedos de la izquierda = acordes", false), std::make_unique<juce::AudioParameterBool>(ParameterID("usa_golpe", 1), "Manotazo = tambor", false));
  for (auto& g : GESTOS) l.add(std::make_unique<juce::AudioParameterFloat>(ParameterID(juce::String("g_") + g.id, 1), u8(g.nombre), juce::NormalisableRange<float>(0, 1), 0.f, pct)); return l;
}
IcpProcessor::IcpProcessor() : AudioProcessor(BusesProperties().withOutput("Principal", juce::AudioChannelSet::stereo(), true)), Thread("Hiperhilo Ojo"), ap(*this, nullptr, "HIPERHILO", diseno()) {
  for (int i = 0; i < N_PERILLAS; ++i) pp[i] = ap.getRawParameterValue(PERILLAS[(size_t)i].id); for (int i = 0; i < N_GESTOS; ++i) { const auto id = juce::String("g_") + GESTOS[(size_t)i].id; pg[i] = ap.getRawParameterValue(id); gp[i] = ap.getParameter(id); } for (int i = 0; i < 14; ++i) px[i] = ap.getRawParameterValue(IDX[i]); gestosDeFabrica(); if (auto x = juce::parseXML(carpeta().getChildFile("gestos.xml"))) ponGestos(juce::ValueTree::fromXml(*x), false);
  carga(fabrica()[0].nombre); if (auto x = juce::parseXML(carpeta().getChildFile("calibracion.xml"))) { invertidas = x->getIntAttribute("invertidas") != 0; for (int k = 0; k < 2; ++k) if (auto* e = x->getChildByName(k ? "izq" : "der")) { Calib c{(float)e->getDoubleAttribute("ab", 1.8), (float)e->getDoubleAttribute("ce", 1), (float)e->getDoubleAttribute("base", .2)}; if (c.ab - c.ce > .2f && c.base > .02f) manos.ponCalibracion(k, c); } }
  startTimerHz(60);
}
IcpProcessor::~IcpProcessor() { stopTimer(); stopThread(2000); }
void IcpProcessor::prepareToPlay(double sr, int) { for (int i = 0; i < N_PERILLAS; ++i) motor.perilla[i] = pp[i]->load(); motor.prepara(sr); }
void IcpProcessor::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer& midi) {
  juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); if (b.getNumChannels() < 2) { b.clear(); return; } auto& m = motor; if (callar.exchange(false)) m.calla();
  for (int i = 0; i < N_PERILLAS; ++i) m.perilla[i] = pp[i]->load(std::memory_order_relaxed); const bool cam = !isNonRealtime() && ojoVivo();   // al exportar manda la automatización
  for (int i = 0; i < N_GESTOS; ++i) { m.gesto[i] = cam && manos.vale[i].load(std::memory_order_relaxed) ? manos.vivo[i].load(std::memory_order_relaxed) : pg[i]->load(std::memory_order_relaxed); gestoVisto[i].store(m.gesto[i], std::memory_order_relaxed); }
  auto e = [&](int i) { return (int)std::lround(px[i]->load(std::memory_order_relaxed)); }; m.estiloA = e(X_EA); m.estiloB = e(X_EB); m.raiz = e(X_RAIZ); m.escala = e(X_ESC); m.octava = e(X_OCT); m.acomodo = e(X_ACO); if (m.modoMidi != e(X_MIDI)) { m.calla(); m.modoMidi = e(X_MIDI); } m.estira = px[X_EST]->load(); m.velVib = px[X_VVIB]->load(); m.velTrem = px[X_VTRE]->load();
  { const juce::SpinLock::ScopedTryLockType l(csMapa); if (l.isLocked()) copia = mp; } m.mapa = copia;
  double bpm = 120; if (auto* h = getPlayHead()) if (const auto x = h->getPosition()) if (const auto t = x->getBpm()) if (*t > 20) bpm = *t; static constexpr float DIV[6] = {.25f, .5f, .75f, 1, 1.5f, 2}; m.tiempoDelay = (float)(60 / bpm) * DIV[e(X_ECO)];
  float *L = b.getWritePointer(0), *R = b.getWritePointer(1); int k = 0;
  for (const auto mm : midi) { const int t = juce::jlimit(0, n, mm.samplePosition); if (t > k) { m.corre(L + k, R + k, t - k); k = t; } const auto x = mm.getMessage(); if (x.isNoteOn()) m.notaOn(x.getNoteNumber(), x.getFloatVelocity()); else if (x.isNoteOff()) m.notaOff(x.getNoteNumber()); else if (x.isPitchWheel()) m.rueda((float)(x.getPitchWheelValue() - 8192) / 8192.f); else if (x.isSustainPedalOn()) m.pedal(true); else if (x.isSustainPedalOff()) m.pedal(false); else if (x.isAllNotesOff() || x.isAllSoundOff()) m.calla(); }
  if (k < n) m.corre(L + k, R + k, n - k); midi.clear(); for (int c = 2; c < b.getNumChannels(); ++c) b.clear(c, 0, n); for (int i = 0; i < N_PERILLAS; ++i) modVisto[i].store(m.mod[i], std::memory_order_relaxed);
}
// ---- Ojo ----
juce::File IcpProcessor::buscaOjo() {
 #if JUCE_MAC
  for (auto* c : {"/Applications/Hiperhilo Ojo.app", "~/Applications/Hiperhilo Ojo.app"}) if (juce::File f(c); f.exists()) return f;
 #elif JUCE_WINDOWS
  for (auto d : {juce::File::getSpecialLocation(juce::File::globalApplicationsDirectory), juce::File::getSpecialLocation(juce::File::windowsLocalAppData).getChildFile("Programs")}) if (auto f = d.getChildFile("Hiperhilo Ojo/Hiperhilo Ojo.exe"); f.existsAsFile()) return f;
 #endif
  return {};
}
void IcpProcessor::lanza() {
  lanzado = juce::Time::getMillisecondCounter(); const auto f = buscaOjo(); if (!f.exists()) { aviso = u8("No encuentro la app Hiperhilo Ojo. Vuelve a correr el instalador."); return; } aviso = "Abriendo el Ojo...";
 #if JUCE_MAC
  juce::ChildProcess().start(juce::StringArray{"/usr/bin/open", "-g", f.getFullPathName(), "--args", "--desde-plugin"});
 #else
  f.startAsProcess("--desde-plugin");
 #endif
}
void IcpProcessor::prendeOjo(bool s) { pedido = s; aviso = {}; lanzado = latido = 0; if (s) { if (!isThreadRunning()) startThread(juce::Thread::Priority::high); } else { signalThreadShouldExit(); manos.perdido(); } }
void IcpProcessor::run() {
  juce::DatagramSocket s; int p = 9101; while (p < 9109 && !s.bindToPort(p, "127.0.0.1")) ++p; lleno = p == 9109; if (lleno) { while (!threadShouldExit()) wait(200); return; } float f[256];
  while (!threadShouldExit()) { if (s.waitUntilReady(true, 200) != 1) { if (!ojoVivo()) manos.perdido(); continue; } const int n = s.read(f, sizeof f, false); if (n > 0 && n % 4 == 0) recibe(f, n / 4); }
}
void IcpProcessor::recibe(const float* f, int n) { Paquete p; if (!Paquete::lee(f, n, p)) return; if (invertidas) std::swap(p.m[0], p.m[1]); ultimo = juce::Time::getMillisecondCounter(); manos.paso(p); }
void IcpProcessor::guardaCalibracion() { juce::XmlElement x("CALIBRACION"); x.setAttribute("invertidas", invertidas ? 1 : 0); for (int k = 0; k < 2; ++k) { const auto c = manos.calibracion(k); auto* e = x.createNewChildElement(k ? "izq" : "der"); e->setAttribute("ab", c.ab); e->setAttribute("ce", c.ce); e->setAttribute("base", c.base); } carpeta().createDirectory(); x.writeTo(carpeta().getChildFile("calibracion.xml")); }
void IcpProcessor::invierte(bool b) { if (b == invertidas) return; invertidas = b; const auto d = manos.calibracion(0), i = manos.calibracion(1); manos.ponCalibracion(0, i); manos.ponCalibracion(1, d); guardaCalibracion(); ++version; }   // es de la camara de esta compu, no del proyecto
void IcpProcessor::timerCallback() {
  manos.usaHilos = px[X_HIL]->load() > .5f; manos.usaDedos = px[X_DED]->load() > .5f; manos.usaGolpe = px[X_GOL]->load() > .5f; const auto t = juce::Time::getMillisecondCounter(); const bool viv = pedido && ojoVivo();
  if (pedido) { if (!isThreadRunning()) startThread(juce::Thread::Priority::high); if (t - latido > 1000) { latido = t; juce::DatagramSocket s; const char v[] = "hiperhilo"; s.write("127.0.0.1", 9100, v, (int)sizeof v - 1); } if (lleno) aviso = "Hay demasiados Hiperhilo abiertos con el Ojo."; else if (viv) aviso = {}; else if (t - lanzado > 15000) lanza(); }
  if (const int a = manos.estado().aviso; a != avisoCal) { avisoCal = a; if (a == 1 || a == 2) guardaCalibracion(); if (a == 4) { guardaGestos(); ++version; } }
  // Poses que aprietan botones: hay que sostenerlas un cuarto de segundo, y soltarlas para volver a apretar
  { const auto m = mapa(); for (int i = 0; i < N_POSES; ++i) { const int d = m[(size_t)(POSE1 + i)][0].destino; const float x = viv && manos.vale[POSE1 + i] ? manos.vivo[POSE1 + i].load() : 0.f; if (x < .3f) { armada[i] = true; desdePose[i] = t; } else if (x < .75f) desdePose[i] = t; else if (d >= N_PERILLAS && armada[i] && t - desdePose[i] > 250) { armada[i] = false; aprieta(d - N_PERILLAS); } } }
  // Los gestos se escriben como parámetros para poder grabarlos como automatización
  for (int i = 0; i < N_GESTOS; ++i) { const bool v = viv && manos.vale[i]; if (v != tocando[i]) { tocando[i] = v; if (v) gp[i]->beginChangeGesture(); else { if (i >= POSE1) gp[i]->setValueNotifyingHost(0); gp[i]->endChangeGesture(); }   /* al irse la camara nada se queda pegado; las perillas si se quedan donde estaban */ enviado[i] = -1; } if (!v) continue; const float x = manos.vivo[i]; if (std::fabs(x - enviado[i]) > .002f || ((x == 0 || x == 1) && x != enviado[i])) { enviado[i] = x; gp[i]->setValueNotifyingHost(x); } }
}
// ---- Presets y estado ----
juce::File IcpProcessor::carpeta() { return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile(
 #if JUCE_MAC
  "Application Support/"
 #endif
  "Natural Waves/Hiperhilo"); }
const std::vector<Preset>& IcpProcessor::fabrica() {
  static const std::vector<Preset> f = [] { std::vector<Preset> v;
    auto mas = [&](const char* n, int a, int b, std::vector<std::pair<int, float>> p, int esc = 0, int aco = 0, float est = 2) { v.push_back({u8(n), a, b, std::move(p), esc, aco, est}); };
    mas("Contacto", 0, 2, {{FILTRO, .5f}});
    mas("Humo negro", 1, 4, {{FILTRO, .5f}, {ATAQUE, .3f}, {REVERB, .4f}, {REVTAM, .8f}, {RELAJA, .6f}, {BRILLO, .4f}});
    mas("Subsuelo", 2, 5, {{FILTRO, .28f}, {DRIVE, .35f}, {DESAFINE, .4f}, {SOSTEN, .8f}, {REVERB, .35f}, {DELAY, .1f}}, 2);
    mas("Lluvia ácida", 3, 0, {{FILTRO, .6f}, {DELAY, .4f}, {DELAYFB, .6f}, {REVERB, .4f}, {CAIDA, .7f}, {SOSTEN, .3f}}, 5);
    mas("Coro binario", 4, 1, {{FILTRO, .55f}, {ATAQUE, .5f}, {RELAJA, .7f}, {REVERB, .55f}, {REVTAM, .9f}, {SOSTEN, .8f}}, 3);
    mas("Turbina", 5, 2, {{FILTRO, .45f}, {DRIVE, .45f}, {CAIDA, .3f}, {SOSTEN, .4f}, {REVERB, .2f}}, 2, 0, -5);
    mas("Espejismo", 0, 3, {{FILTRO, .65f}, {CAIDA, .75f}, {DELAY, .25f}, {REVERB, .35f}}, 6, 1);
    mas("Sirena", 4, 2, {{FILTRO, .5f}, {ATAQUE, .2f}, {DELAY, .3f}, {REVERB, .5f}, {SOSTEN, .9f}}, 0, 0, 12); return v; }();
  return f;
}
juce::StringArray IcpProcessor::nombres() const { juce::StringArray a; for (auto& p : fabrica()) a.add(p.nombre); auto fs = carpeta().getChildFile("Presets").findChildFiles(juce::File::findFiles, false, "*.xml"); fs.sort(); for (auto& f : fs) a.addIfNotAlreadyThere(f.getFileNameWithoutExtension()); return a; }
void IcpProcessor::carga(const juce::String& n) {
  auto pon = [&](const juce::String& id, float v) { if (auto* p = ap.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); };
  for (auto& f : fabrica()) if (f.nombre == n) { for (auto& p : PERILLAS) pon(p.id, p.def); for (auto& [i, v] : f.perillas) pon(PERILLAS[(size_t)i].id, v); pon("estilo_a", (float)f.a); pon("estilo_b", (float)f.b); pon("escala", (float)f.escala); pon("acomodo", (float)f.acomodo); pon("estira", f.estira); nombre = n; sucio = false; ++version; return; }
  if (auto x = juce::parseXML(carpeta().getChildFile("Presets").getChildFile(n + ".xml"))) { auto t = juce::ValueTree::fromXml(*x); for (auto* c : {"MAPA", "POSES"}) t.removeChild(t.getChildWithName(c), nullptr); t.setProperty("ojo", pedido.load(), nullptr); t.setProperty("zoom", zoom.load(), nullptr); aplica(t); nombre = n; sucio = false; ++version; }
}
void IcpProcessor::paso(int d) { const auto a = nombres(); if (a.size()) carga(a[(juce::jmax(0, a.indexOf(nombre)) + d + a.size()) % a.size()]); }
bool IcpProcessor::guarda(const juce::String& n0) { auto n = juce::File::createLegalFileName(n0.trim()); if (n.isEmpty()) return false; for (auto& f : fabrica()) if (f.nombre == n) n << " 2"; auto d = carpeta().getChildFile("Presets"); if (!d.createDirectory()) return false; auto t = estado(); t.setProperty("ojo", false, nullptr); auto x = t.createXml(); if (!x || !x->writeTo(d.getChildFile(n + ".xml"))) return false; nombre = n; sucio = false; ++version; return true; }
juce::String IcpProcessor::nombreAccion(int d) { return d < 0 ? juce::String("Nada") : d < N_PERILLAS ? u8(PERILLAS[(size_t)d].nombre) : u8(BOTONES[(size_t)(d - N_PERILLAS)].nombre); }
void IcpProcessor::gestosDeFabrica() { ponMapa(mapaDeFabrica()); for (int i = 0; i < N_POSES; ++i) { Pose p; nombrePose[i] = "Pose " + juce::String(i + 1); if (i < 4) { p.hay = p.deFabrica = true; p.mano = 1; std::copy(POSES_LISTAS[i].dedos, POSES_LISTAS[i].dedos + 5, p.vec); nombrePose[i] = u8(POSES_LISTAS[i].nombre); } manos.ponPose(i, p); } ++version; }
void IcpProcessor::cambiaMapa(int g, Ruta r) { auto m = mapa(); asigna(m, g, r); ponMapa(m); guardaGestos(); ++version; updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true)); }
void IcpProcessor::aprieta(int b) {
  accionVista = N_PERILLAS + b; accionT = juce::Time::getMillisecondCounter(); auto gira = [&](const char* id) { auto* p = ap.getParameter(id); const int v = juce::roundToInt(p->convertFrom0to1(p->getValue())); p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1((float)((v + 1) % N_ESTILOS))); p->endChangeGesture(); };
  switch (b) { case B_ESTILO_A: gira("estilo_a"); break; case B_ESTILO_B: gira("estilo_b"); break; case B_SONIDO_SIG: paso(1); break; case B_SONIDO_ANT: paso(-1); break; case B_HILOS: { auto* p = ap.getParameter("usa_hilos"); p->beginChangeGesture(); p->setValueNotifyingHost(p->getValue() > .5f ? 0.f : 1.f); p->endChangeGesture(); break; } case B_SILENCIO: callar = true; break; default: break; }
}
juce::ValueTree IcpProcessor::gestos() const {
  juce::ValueTree t("GESTOS"), m("MAPA"), q("POSES"); t.setProperty("v", 2, nullptr); const auto mm = mapa(); for (int g = 0; g < N_FUENTES; ++g) if (const auto r = mm[(size_t)g][0]; r.destino >= 0) m.appendChild(juce::ValueTree("R", {{"g", GESTOS[(size_t)g].id}, {"d", r.destino < N_PERILLAS ? PERILLAS[(size_t)r.destino].id : BOTONES[(size_t)(r.destino - N_PERILLAS)].id}, {"c", r.cant}}), nullptr);
  for (int i = 0; i < N_POSES; ++i) if (const auto p = manos.pose(i); p.hay) { juce::StringArray v; for (float x : p.vec) v.add(juce::String(x, 4)); q.appendChild(juce::ValueTree("P", {{"i", i}, {"mano", p.mano}, {"fab", p.deFabrica}, {"nombre", nombrePose[i]}, {"v", v.joinIntoString(" ")}}), nullptr); } t.appendChild(m, nullptr); t.appendChild(q, nullptr); return t;
}
void IcpProcessor::guardaGestos() { if (auto x = gestos().createXml()) { carpeta().createDirectory(); x->writeTo(carpeta().getChildFile("gestos.xml")); } }
// viejo = de la version 0.1, con varias acciones por gesto: se queda la primera, y se quita el vibrato por inclinar
bool IcpProcessor::ponGestos(const juce::ValueTree& t, bool viejo) {
  const auto mt = t.getChildWithName("MAPA"), qt = t.getChildWithName("POSES"); if (!mt.isValid()) return false; Mapa m{};
  for (auto r : mt) { int g = -1, d = -1; for (int i = 0; i < N_FUENTES; ++i) if (r["g"].toString() == GESTOS[(size_t)i].id) g = i; for (int i = 0; i < N_PERILLAS; ++i) if (r["d"].toString() == PERILLAS[(size_t)i].id) d = i; for (int i = 0; i < N_BOTONES; ++i) if (r["d"].toString() == BOTONES[(size_t)i].id && g >= POSE1) d = N_PERILLAS + i; const float c = (float)r["c"]; if (g < 0 || d < 0 || !std::isfinite(c) || m[(size_t)g][0].destino >= 0 || (viejo && g == D_GIRO && d == VIBRATO)) continue; bool ya = false; for (auto& x : m) ya |= x[0].destino == d; if (!ya) m[(size_t)g][0] = {d, juce::jlimit(-1.f, 1.f, c)}; }
  Pose ps[N_POSES]; juce::String ns[N_POSES]; for (int i = 0; i < N_POSES; ++i) { ns[i] = "Pose " + juce::String(i + 1); if (viejo) { ps[i] = manos.pose(i); ns[i] = nombrePose[i]; } }
  for (auto p : qt) { const int i = p["i"]; auto v = juce::StringArray::fromTokens(p["v"].toString(), " ", ""); if (i < 0 || i >= N_POSES || v.size() != N_FORMA) continue; Pose q; q.hay = true; q.deFabrica = (bool)p["fab"]; q.mano = juce::jlimit(0, 1, (int)p["mano"]); for (int k = 0; k < N_FORMA; ++k) q.vec[k] = juce::jlimit(-3.f, 3.f, v[k].getFloatValue()); ps[i] = q; ns[i] = p["nombre"].toString(); }
  for (int i = 0; i < N_POSES; ++i) { manos.ponPose(i, ps[i]); nombrePose[i] = ns[i]; } ponMapa(m); return true;
}
juce::ValueTree IcpProcessor::estado() { auto t = ap.copyState(); t.setProperty("v", 2, nullptr); t.setProperty("nombre", nombre, nullptr); t.setProperty("ojo", pedido.load(), nullptr); t.setProperty("zoom", zoom.load(), nullptr); for (auto* c : {"MAPA", "POSES"}) t.removeChild(t.getChildWithName(c), nullptr); auto g = gestos(); while (g.getNumChildren()) { auto c = g.getChild(0); g.removeChild(0, nullptr); t.appendChild(c, nullptr); } return t; }
void IcpProcessor::aplica(const juce::ValueTree& t0) {
  if (!t0.hasType("HIPERHILO")) return; auto t = t0.createCopy(); ponGestos(t, (int)t.getProperty("v", 1) < 2);
  nombre = t["nombre"].toString(); zoom = juce::jlimit(.5f, 2.f, (float)t.getProperty("zoom", .9f)); const bool o = t["ojo"]; for (auto* c : {"MAPA", "POSES"}) t.removeChild(t.getChildWithName(c), nullptr); ap.replaceState(t); if (o != pedido) { pedido = o; lanzado = latido = 0; } sucio = false; ++version;
}
void IcpProcessor::getStateInformation(juce::MemoryBlock& b) { if (auto x = estado().createXml()) copyXmlToBinary(*x, b); }
void IcpProcessor::setStateInformation(const void* d, int n) { if (auto x = getXmlFromBinary(d, n)) aplica(juce::ValueTree::fromXml(*x)); }
juce::AudioProcessorEditor* IcpProcessor::createEditor() { return new IcpEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new IcpProcessor(); }
