#pragma once
#include "../PluginProcessor.h"
class Lienzo : public juce::Component, private juce::Timer {
public:
  explicit Lienzo(IcpProcessor&); ~Lienzo() override { stopTimer(); setLookAndFeel(nullptr); }
  void paint(juce::Graphics&) override; void resized() override { fondo = {}; } void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override; void mouseMove(const juce::MouseEvent&) override; void mouseDoubleClick(const juce::MouseEvent&) override; void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
  using R = juce::Rectangle<float>;
private:
  struct Zona { enum T { Nada, Perilla, EstiloA, EstiloB, Mezcla, Ficha, Mas, Ajuste, Modo, Ojo, Calibra, Antes, Despues, Nombre, Guarda, Ensena, Estira, Pestana, Quitar, PoseNombre, Fabrica } t = Nada; int i = 0, j = 0; R r; bool operator==(const Zona& o) const { return t == o.t && i == o.i && j == o.j; } };
  void timerCallback() override; void pintaFondo(juce::Graphics&); void telar(juce::Graphics&); void perillas(juce::Graphics&); void estilos(juce::Graphics&); void gestos(juce::Graphics&); void ajustes(juce::Graphics&); void poses(juce::Graphics&); void accion(juce::Graphics&, const Zona&); void cambio() { pr.sucio = true; }
  void zonas(); Zona busca(juce::Point<float>) const; juce::Point<float> aqui(const juce::MouseEvent& e) const { return e.position / escala(); } float escala() const { return (float)getWidth() / 1280.f; }
  juce::RangedAudioParameter* par(const Zona&) const; void menuDestino(int g, int j, R); void menuPar(const char* id, R); void pideNombre(const juce::String& t, const juce::String& v, std::function<void(juce::String)>); juce::String ayuda() const; static juce::String corto(int destino);
  juce::Font tek(float h) const { return juce::Font(juce::FontOptions(tCh)).withHeight(h); } juce::Font b6(float h) const { return juce::Font(juce::FontOptions(t6)).withHeight(h); } juce::Font b7(float h) const { return juce::Font(juce::FontOptions(t7)).withHeight(h); }
  struct Lf : juce::LookAndFeel_V4 { Lf(); juce::Font getPopupMenuFont() override { return juce::Font(juce::FontOptions(t)).withHeight(17.f); } juce::Typeface::Ptr t; } lf;
  IcpProcessor& pr; juce::Typeface::Ptr tCh, t6, t7; juce::Image fondo; float fondoE = 0; bool vivoAntes = false; std::vector<Zona> zs; Zona sobre, act; float ini = 0; juce::Point<float> p0; bool movio = false; float vib[5]{}, fase = 0; int version = -1; std::unique_ptr<juce::AlertWindow> dlg; int quieto = 0, pest = 0; juce::uint32 avisoT = 0; int avisoN = 0;
};
