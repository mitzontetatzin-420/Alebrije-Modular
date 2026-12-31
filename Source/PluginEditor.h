#pragma once
#include "ui/Lienzo.h"
class IcpEditor : public juce::AudioProcessorEditor {
public:
  explicit IcpEditor(IcpProcessor& p) : AudioProcessorEditor(p), pr(p), lienzo(p) { addAndMakeVisible(lienzo); setResizable(true, true); setResizeLimits(768, 480, 2560, 1600); getConstrainer()->setFixedAspectRatio(1.6); const float z = p.zoom; setSize(juce::roundToInt(1280 * z), juce::roundToInt(800 * z)); listo = true; }
  void resized() override { lienzo.setBounds(getLocalBounds()); if (listo) pr.zoom = (float)getWidth() / 1280.f; }
  IcpProcessor& pr; Lienzo lienzo; bool listo = false;
};
