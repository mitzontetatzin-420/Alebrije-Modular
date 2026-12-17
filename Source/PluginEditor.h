#pragma once
#include "ui/Lienzo.h"
class AleEditor : public juce::AudioProcessorEditor {
public:
  explicit AleEditor(AleProcessor& p) : AudioProcessorEditor(p), pr(p), lienzo(p) { addAndMakeVisible(lienzo); setResizable(true, true); setResizeLimits(800, 500, 3200, 2000); getConstrainer()->setFixedAspectRatio(1.6); float z = p.zoom; setSize(juce::roundToInt(1600 * z), juce::roundToInt(1000 * z)); listo = true; }
  void resized() override { lienzo.setBounds(getLocalBounds()); if (listo) pr.zoom = (float)getWidth() / 1600.f; }
  AleProcessor& pr; Lienzo lienzo; bool listo = false;
};
