#pragma once
#ifdef ALE_PROJUCER
#include <AppConfig.h>  // armado con Projucer (Android)
#endif
#include <juce_audio_utils/juce_audio_utils.h>
#include "Branding.h"
#include "motor/Motor.h"
struct ParamAle : juce::AudioParameterFloat {
  ParamAle(const ale::Param& p, int i) : AudioParameterFloat(juce::ParameterID(juce::String(p.id).replaceCharacter('.', '_'), 1), juce::String::fromUTF8(p.nombre.c_str()), p.esc == ale::Esc::Op ? juce::NormalisableRange<float>(0, 1, 1.f / (float)(p.ops.size() - 1)) : juce::NormalisableRange<float>(0, 1), p.def,
    juce::AudioParameterFloatAttributes().withAutomatable(p.autom).withStringFromValueFunction([i](float v, int) { return juce::String::fromUTF8(ale::reg().params[(size_t)i].texto(v).c_str()); })) {}
};
class AleProcessor : public juce::AudioProcessor {
public:
  AleProcessor();
  void prepareToPlay(double, int) override; void releaseResources() override {} bool isBusesLayoutSupported(const BusesLayout&) const override; void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override; using AudioProcessor::processBlock;
  juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; } const juce::String getName() const override { return ALE_NAME; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 5; }
  int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram(int) override {} const juce::String getProgramName(int) override { return ALE_NAME; } void changeProgramName(int, const juce::String&) override {}
  void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*, int) override;
  ale::Parche parche() const; void carga(const ale::Parche&, bool recuerda = true); void cables(std::vector<ale::Cable>); void cantidad(int entrada, float); std::vector<ale::Cable> cables() const;
  void recuerda(); bool deshace(); bool hayDeshacer() const { return !atras.empty(); }
  static std::unique_ptr<juce::XmlElement> aXml(const ale::Parche&); static bool deXml(const juce::XmlElement&, ale::Parche&);
  juce::String nombre() const { const juce::ScopedLock l(cs); return juce::String::fromUTF8(act.nombre.c_str()); }
  ParamAle& par(int i) { return *ps[(size_t)i]; } ale::Motor motor; std::atomic<float> zoom{.75f}; std::atomic<int> version{0}; juce::MidiKeyboardState teclado;
private:
  void aplica(); std::vector<float> entrada; std::vector<ParamAle*> ps; ale::Parche act; std::vector<ale::Parche> atras; juce::CriticalSection cs, csPlan;
  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AleProcessor)
};
