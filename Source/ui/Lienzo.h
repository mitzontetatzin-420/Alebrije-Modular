// La pantalla de modulos: dibujo del alebrije, perillas, agujeros y cables.
#pragma once
#include "../PluginProcessor.h"
#include <map>
struct Fuentes { juce::Typeface::Ptr chango, b6, b7; static Fuentes& f(); juce::Font t(float px) const, s(float px) const, n(float px) const; };
class Lienzo : public juce::Component, private juce::Timer {
public:
  explicit Lienzo(AleProcessor&); ~Lienzo() override { stopTimer(); }
  void paint(juce::Graphics&) override; void resized() override;
  void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override; void mouseDoubleClick(const juce::MouseEvent&) override; void mouseMove(const juce::MouseEvent&) override; void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void mouseExit(const juce::MouseEvent&) override { encima = -1; }
  struct Perilla { int p; float x, y, d; juce::String lab; juce::Colour hilo, fg; int vis = 0; };
  struct Barra { int p; float x, y, h; juce::Colour c; float w = 12; int p2 = -1; int vis = 0; };
  struct Jack { bool sale; int id; float x, y; juce::String lab; juce::Colour fg; int onda; int vis = 0; };
  struct Tipo { int p; juce::Rectangle<float> r; juce::String fijo; float px = 13; int vis = 0; };
  struct Paso { int p; juce::Rectangle<float> r; int l, i, pv, ps; };
  struct Sonido { juce::String nombre, clase; juce::File f; int fab; };
  struct Panel { juce::String nombre; juce::Rectangle<float> r; juce::Colour bg, fg, orilla; std::vector<int> extra; int vis = 0; };
  struct Texto { juce::String t; float x, y, w, px; juce::Colour c; bool titulo; juce::Colour fondo; int vis = 0; };
  struct Boton { juce::String t; juce::Rectangle<float> r; std::vector<int> extra; int que; int vis = 0; };
  std::vector<Perilla> perillas; std::vector<Barra> barras; std::vector<Jack> jacks; std::vector<Tipo> tipos; std::vector<Panel> paneles; std::vector<Texto> textos; std::vector<Boton> botones;
  bool movil = false; bool hayAlgo(juce::Point<float> u) const; void zoomA(float z, juce::Point<float> ancla); float zoomActual() const { return esc(); } juce::Point<float> origen() const { return org; } void sondea() { timerCallback(); } void letreroNada() { letreroT = 0; } void abreTarjeta(const juce::String&, const std::vector<int>&, juce::Point<float>); int tarjetaFilas() const { return (int)tar.filas.size(); } bool verCables = true; int vista = 0; void cambiaVista(int); std::vector<Paso> pasos; std::vector<Sonido> sonidos; int primero = 0, modoPaso = 0;
private:
  void timerCallback() override; void arma(); void arma2(); void fondoTocar(juce::Graphics&); void pintaSecuencia(juce::Graphics&, juce::Rectangle<float>); void pintaTocar(juce::Graphics&, juce::Rectangle<float>); void leeSonidos(); void cargaSonido(int); int pasoEn(juce::Point<float>) const; int teclaEn(juce::Point<float>) const; juce::Rectangle<float> tecla(int) const; void ponPaso(juce::Point<float>, bool); void ponPad(juce::Point<float>); int destino(int eje) const; bool conecta(int j); template <class T> bool va(const T& x) const { return x.vis == vista || x.vis == -1; } void dibujaFondo(juce::Graphics&); void dibujaCables(juce::Graphics&); void perilla(juce::Graphics&, const Perilla&); void cable(juce::Graphics&, juce::Point<float>, juce::Point<float>, juce::Colour);
  juce::Point<float> pt(const juce::MouseEvent& e) const { return (e.position + org) / esc(); } float esc() const { return movil && zm > 0 ? zm : (float)getWidth() / 1600.f; } void sucio(juce::Rectangle<float> r) { repaint((r * esc() - org).getSmallestIntegerContainer().expanded(2)); }
  // celular: acercar con dos dedos, mover con uno, varias teclas a la vez
  float zm = 0, zfit = 1; juce::Point<float> org, gm, go, ultimo; std::map<int, juce::Point<float>> dedos; std::map<int, int> teclaDedo; bool gesto = false, enVacio = false; float g0 = 1, gd = 1; juce::uint32 presT = 0; int presJ = -1; ale::Cable presC{}, tiraDe{}; bool tiraJalada = false; float manoV0 = 0; int listaK = -1; float listaY = 0; bool listaS = false; void ajustaVista(); void iniciaGesto(); void suelta();
  int jackEn(juce::Point<float>, float radio = 15) const; int ctlEn(juce::Point<float>) const; juce::Rectangle<float> zona(int p) const; void menu(); void aviso(const juce::String&); void ponParam(int p, float v);
  struct Tarjeta { bool abierta = false; juce::String titulo; std::vector<int> filas; juce::Rectangle<float> r; } tar; int filaEn(juce::Point<float>) const; juce::Rectangle<float> barraFila(int) const;
  AleProcessor& pr; juce::Image fondo, capa; int vistaFondo = -1, linea = -1, teclaMano = -1, ruedaMano = -1; bool pad = false, silencio = false; std::array<int, 4> pasoVisto{-2, -2, -2, -2}; juce::uint64 tecVistas[2]{}; float rv[2]{}; float escFondo = 0; std::vector<float> visto; int verVista = -1; juce::String letrero; int letreroT = 0;
  int mano = -1; float manoV = 0, manoY = 0; bool horizontal = false; int cant = -1; float cantV = 0; struct { bool si = false, sale = false; int id = -1, color = 0; float cantidad = 1; juce::Point<float> p, p0; bool colgada = false; } tira; int encima = -1, leds = -1; int color = 0; std::unique_ptr<juce::FileChooser> archivo; bool teclas[18]{};
};
