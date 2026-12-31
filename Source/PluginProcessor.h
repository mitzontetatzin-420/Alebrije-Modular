#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Branding.h"
#include "motor/Manos.h"
#include "motor/Motor.h"
inline juce::String u8(const char* s) { return juce::String::fromUTF8(s); }
struct Preset { juce::String nombre; int a = 0, b = 2; std::vector<std::pair<int, float>> perillas; int escala = 0, acomodo = 0; float estira = 2; };
class IcpProcessor : public juce::AudioProcessor, private juce::Timer, private juce::Thread {
public:
  IcpProcessor(); ~IcpProcessor() override;
  void prepareToPlay(double, int) override; void releaseResources() override {} bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
  void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override; using AudioProcessor::processBlock;
  juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return ICP_NAME; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 8; }
  int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram(int) override {} const juce::String getProgramName(int) override { return ICP_NAME; } void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*, int) override;
  // Presets
  static const std::vector<Preset>& fabrica(); juce::StringArray nombres() const; void carga(const juce::String& nombre); void paso(int d); bool guarda(const juce::String& nombre); juce::String actual() const { return nombre; } static juce::File carpeta();
  // Ojo
  void prendeOjo(bool); bool ojoPedido() const { return pedido; } bool ojoVivo() const { return juce::Time::getMillisecondCounter() - ultimo.load() < 1200; } juce::String avisoOjo() const { return aviso; } static juce::File buscaOjo();
  void recibe(const float*, int);        // un paquete del Ojo
  icp::Mapa mapa() const { const juce::SpinLock::ScopedLockType l(csMapa); return mp; } void ponMapa(const icp::Mapa& m) { const juce::SpinLock::ScopedLockType l(csMapa); mp = m; }
  juce::AudioProcessorValueTreeState ap; icp::Motor motor; icp::Manos manos; std::atomic<float> zoom{.9f}; juce::String nombrePose[icp::N_POSES]; std::atomic<bool> sucio{false}, invertidas{false}; void invierte(bool); std::atomic<int> accionVista{-1}; std::atomic<juce::uint32> accionT{0};
  void guardaGestos(); void gestosDeFabrica(); static juce::String nombreAccion(int destino); void aprieta(int boton); void cambiaMapa(int gesto, icp::Ruta); std::atomic<int> version{0};
  std::atomic<float> gestoVisto[icp::N_GESTOS]{}, modVisto[icp::N_PERILLAS]{};
private:
  void timerCallback() override; void run() override; juce::ValueTree estado(); void aplica(const juce::ValueTree&); void lanza(); void guardaCalibracion();
  std::atomic<float>*pp[icp::N_PERILLAS]{}, *pg[icp::N_GESTOS]{}, *px[14]{}; juce::RangedAudioParameter* gp[icp::N_GESTOS]{}; bool tocando[icp::N_GESTOS]{}; float enviado[icp::N_GESTOS]{};
  mutable juce::SpinLock csMapa; icp::Mapa mp{}, copia{}; juce::String nombre, aviso; std::atomic<bool> pedido{false}, lleno{false}; std::atomic<juce::uint32> ultimo{0}; juce::uint32 latido = 0, lanzado = 0; int avisoCal = 0; bool armada[icp::N_POSES]{}; juce::uint32 desdePose[icp::N_POSES]{}; std::atomic<bool> callar{false}; juce::ValueTree gestos() const; bool ponGestos(const juce::ValueTree&, bool viejo);
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(IcpProcessor)
};
