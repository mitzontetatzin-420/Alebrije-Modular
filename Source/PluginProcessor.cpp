#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace ale;
AleProcessor::AleProcessor() : AudioProcessor(BusesProperties().withInput("Audio externo", juce::AudioChannelSet::stereo(), false).withOutput("Principal", juce::AudioChannelSet::stereo(), true)) {
  auto& R = reg(); for (size_t i = 0; i < R.params.size(); ++i) { auto* p = new ParamAle(R.params[i], (int)i); ps.push_back(p); addParameter(p); } carga(fabrica(0), false);
 #if JUCE_ANDROID || JUCE_IOS
  motor.sobre = 1;  // en el celular, sin sobremuestreo para que alcance el procesador
 #endif
}
bool AleProcessor::isBusesLayoutSupported(const BusesLayout& l) const { if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false; const auto e = l.getMainInputChannelSet(); return e.isDisabled() || e == juce::AudioChannelSet::stereo() || e == juce::AudioChannelSet::mono(); }
void AleProcessor::prepareToPlay(double sr, int bl) { entrada.assign((size_t)juce::jmax(bl, 8192), 0.f); for (size_t i = 0; i < ps.size(); ++i) motor.v[i] = ps[i]->get(); motor.prepara(sr); setLatencySamples(sr > 80000 ? 0 : 12); }
void AleProcessor::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer& midi) {
  juce::ScopedNoDenormals nd; const int n = b.getNumSamples(); if (b.getNumChannels() < 2) { b.clear(); return; } for (size_t i = 0; i < ps.size(); ++i) motor.v[i].store(ps[i]->get(), std::memory_order_relaxed);
  { double bpm = 0, ppq = 0; bool toca = false; if (auto* h = getPlayHead()) if (const auto x = h->getPosition()) { if (const auto t = x->getBpm()) if (*t > 0) bpm = *t; if (const auto q = x->getPpqPosition()) { ppq = *q; toca = x->getIsPlaying(); } } if (wrapperType == wrapperType_Standalone) { bpm = 0; toca = false; } motor.transporte(bpm, ppq, toca); }
  const float* ext = nullptr; { const int ne = juce::jmin(getMainBusNumInputChannels(), b.getNumChannels()); if (ne > 0 && n <= (int)entrada.size()) { for (int i = 0; i < n; ++i) { float x = 0; for (int c = 0; c < ne; ++c) x += b.getSample(c, i); entrada[(size_t)i] = x / (float)ne; } ext = entrada.data(); } }
  teclado.processNextMidiBuffer(midi, 0, n, true); int k = 0; float *L = b.getWritePointer(0), *R = b.getWritePointer(1);
  for (const auto m : midi) {
    int t = juce::jlimit(0, n, m.samplePosition); if (t > k) { motor.corre(L + k, R + k, t - k, ext ? ext + k : nullptr); k = t; } const auto x = m.getMessage();
    if (x.isNoteOn()) motor.notaOn(x.getNoteNumber(), x.getFloatVelocity()); else if (x.isNoteOff()) motor.notaOff(x.getNoteNumber()); else if (x.isPitchWheel()) motor.rueda((float)(x.getPitchWheelValue() - 8192) / 8192.f); else if (x.isSustainPedalOn()) motor.pedal(true); else if (x.isSustainPedalOff()) motor.pedal(false); else if (x.isAllSoundOff() || x.isAllNotesOff()) motor.calla(); else if (x.isChannelPressure()) motor.presiona((float)x.getChannelPressureValue() / 127.f); else if (x.isAftertouch()) motor.presiona((float)x.getAfterTouchValue() / 127.f); else if (x.isControllerOfType(1)) motor.modula((float)x.getControllerValue() / 127.f);
  }
  if (k < n) motor.corre(L + k, R + k, n - k, ext ? ext + k : nullptr); midi.clear(); for (int c = 2; c < b.getNumChannels(); ++c) b.clear(c, 0, n);
}
Parche AleProcessor::parche() const { const juce::ScopedLock l(cs); auto p = act; for (size_t i = 0; i < ps.size(); ++i) p.v[i] = ps[i]->get(); return p; }
std::vector<Cable> AleProcessor::cables() const { const juce::ScopedLock l(cs); return act.cables; }
void AleProcessor::aplica() { const juce::ScopedLock q(csPlan); auto c = cables(); for (auto& x : c) motor.cantidad(x.e, x.cant); motor.pon(planea(c)); ++version; }
void AleProcessor::recuerda() { auto p = parche(); const juce::ScopedLock l(cs); atras.push_back(p); if (atras.size() > 60) atras.erase(atras.begin()); }
bool AleProcessor::deshace() { Parche p; { const juce::ScopedLock l(cs); if (atras.empty()) return false; p = atras.back(); atras.pop_back(); } carga(p, false); return true; }
void AleProcessor::carga(const Parche& p, bool r) { if (r) recuerda(); { const juce::ScopedLock l(cs); act = p; act.v.resize(ps.size()); } for (size_t i = 0; i < ps.size(); ++i) { float x = i < p.v.size() ? p.v[i] : reg().params[i].def; if (ps[i]->get() != x) ps[i]->setValueNotifyingHost(x); } aplica(); }
void AleProcessor::cables(std::vector<Cable> c) { { const juce::ScopedLock l(cs); act.cables = std::move(c); } aplica(); updateHostDisplay(ChangeDetails().withNonParameterStateChanged(true)); }
void AleProcessor::cantidad(int e, float c) { { const juce::ScopedLock l(cs); for (auto& x : act.cables) if (x.e == e) x.cant = c; } motor.cantidad(e, c); ++version; }
std::unique_ptr<juce::XmlElement> AleProcessor::aXml(const Parche& p) {
  auto x = std::make_unique<juce::XmlElement>("ALEBRIJE"); auto& R = reg(); x->setAttribute("version", 1); x->setAttribute("nombre", juce::String::fromUTF8(p.nombre.c_str())); x->setAttribute("clase", juce::String::fromUTF8(p.clase.c_str()));
  for (size_t i = 0; i < R.params.size(); ++i) { if (std::fabs(p.v[i] - R.params[i].def) < 1e-7f) continue; auto* e = x->createNewChildElement("P"); e->setAttribute("id", juce::String(R.params[i].id)); e->setAttribute("v", juce::String((double)p.v[i], 9)); }
  for (auto& c : p.cables) { auto* e = x->createNewChildElement("C"); e->setAttribute("de", juce::String(R.sals[(size_t)c.s].id)); e->setAttribute("a", juce::String(R.ents[(size_t)c.e].id)); e->setAttribute("cant", juce::String((double)c.cant, 9)); e->setAttribute("color", c.color); } return x;
}
bool AleProcessor::deXml(const juce::XmlElement& x, Parche& p) {
  if (!x.hasTagName("ALEBRIJE") || !x.hasAttribute("version")) return false; auto& R = reg(); p = vacio(); p.nombre = x.getStringAttribute("nombre", "Nuevo").toStdString(); p.clase = x.getStringAttribute("clase").toStdString();
  for (auto* e : x.getChildWithTagNameIterator("P")) { int i = R.p(e->getStringAttribute("id").toStdString()); if (i < 0) continue; double v = e->getDoubleAttribute("v", p.v[(size_t)i]); if (std::isfinite(v)) p.v[(size_t)i] = (float)juce::jlimit(0.0, 1.0, v); }
  for (auto* e : x.getChildWithTagNameIterator("C")) { int s = R.s(e->getStringAttribute("de").toStdString()), d = R.e(e->getStringAttribute("a").toStdString()); if (s < 0 || d < 0) continue; double q = e->getDoubleAttribute("cant", 1); if (!std::isfinite(q)) q = 0; p.cables.erase(std::remove_if(p.cables.begin(), p.cables.end(), [d](auto& c) { return c.e == d; }), p.cables.end()); p.cables.push_back({s, d, (float)juce::jlimit(-1.0, 1.0, q), juce::jlimit(0, 6, e->getIntAttribute("color"))}); } return true;
}
void AleProcessor::getStateInformation(juce::MemoryBlock& m) { auto x = aXml(parche()); x->setAttribute("zoom", (double)zoom.load()); copyXmlToBinary(*x, m); }
void AleProcessor::setStateInformation(const void* d, int n) { if (!d || n < 9) return; if (auto x = getXmlFromBinary(d, n)) { Parche p; if (deXml(*x, p)) { zoom = (float)juce::jlimit(.45, 2.0, x->getDoubleAttribute("zoom", .75)); carga(p, false); } } }
juce::AudioProcessorEditor* AleProcessor::createEditor() { return new AleEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new AleProcessor(); }
