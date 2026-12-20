#pragma once
#include "ui/Lienzo.h"
class AleEditor : public juce::AudioProcessorEditor {
public:
  explicit AleEditor(AleProcessor& p) : AudioProcessorEditor(p), pr(p), lienzo(p) {
    addAndMakeVisible(lienzo);
   #if JUCE_ANDROID || JUCE_IOS
    const bool cel = true;
   #else
    const bool cel = juce::SystemStats::getEnvironmentVariable("ALE_MOVIL", {}).isNotEmpty();
   #endif
    if (cel) { lienzo.movil = true; setResizable(true, false); setResizeLimits(200, 150, 20000, 20000); auto a = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay(); setSize(a ? a->userArea.getWidth() : 900, a ? a->userArea.getHeight() : 420); return; }
    setResizable(true, true); setResizeLimits(800, 500, 3200, 2000); getConstrainer()->setFixedAspectRatio(1.6); float z = p.zoom; setSize(juce::roundToInt(1600 * z), juce::roundToInt(1000 * z)); listo = true; }
  void resized() override { lienzo.setBounds(getLocalBounds()); if (listo) pr.zoom = (float)getWidth() / 1600.f; }
  AleProcessor& pr; Lienzo lienzo; bool listo = false;
};
