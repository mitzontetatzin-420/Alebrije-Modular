#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include "Registro.h"
namespace ale {
constexpr int VOCES = 32, NP = 540, NS = 96, NE = 96;
struct Plan {                                   // parche ya ordenado para tocarse
  struct Tramo { int ini, num; bool lazo; };
  std::vector<int> orden; std::vector<Tramo> tramos;
  std::array<int, NE> src{}; std::array<std::array<uint8_t, NE>, 40> atras{}; std::array<bool, NS> usada{}; bool sal[2]{};
};
std::unique_ptr<Plan> planea(const std::vector<Cable>&);
struct EnvS { int fase = 0; float y = 0, t = 0; bool g = false; };
struct Svf { float a = 0, b = 0; };
struct Voz {
  bool viva = false, gate = false; int nota = 60; float vel = 1, tono = 60, toca = 60, meta = 60, pan = 0, desaf = 0; uint32_t edad = 0, semilla = 1;
  alignas(32) float buf[NS][N] {};
  float oph[9]{}, oder[9]{}, odt[9]{}; EnvS env[6], esal[2]; float lph[2]{}, lt[2]{}; float pk[4]{}, rlp = 0, rhp = 0; float aph = 1, av[2]{}, ay[2]{};
  float esc[3][4]{}; Svf svf[3][2]; Svf voc[3]; float vc[3][3]{}; float seg[4]{}; bool sg[4]{}, rg[2]{}; float rt[2]{}; float mph[9]{}, pend[9][4][4]{}; int pk4[9]{}; float anph = 0, hx[2][4][2]{}, hy[2][4][2]{}, hd = 0, cph = 0;
};
struct Biq { float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1[2]{}, x2[2]{}, y1[2]{}, y2[2]{}; };
struct Efectos {                              // una cadena por cada salida
  Biq banco[14]; std::vector<float> cor, eco[2]; int ci = 0, ei = 0; float lfo = 0, ap[2][12]{}, fb[2]{}, tz[2]{}, tono[2]{}, ant[18]{};
};
class Motor {
public:
  Motor();
  void prepara(double fs);
  void pon(std::unique_ptr<Plan>);                       // desde la pantalla
  void cantidad(int e, float c) { cant[(size_t)e].store(c); }
  std::array<std::atomic<float>, NP> v;                  // perillas de 0 a 1
  void notaOn(int n, float vel); void notaOff(int n); void pedal(bool); void calla(); void rueda(float x) { bend = x; } void modula(float x) { vib = x; } float ruedaUI() const { return bend; } float modulaUI() const { return vib; }
  void transporte(double bpm, double ppq, bool toca) { bpmH = bpm; if (toca) { ppqH = ppq; } anda = toca; nuevaPos = toca; }
  std::array<std::atomic<int>, 4> pasoUI{}; std::atomic<float> bpmUI{120};
  void corre(float* L, float* R, int n, const float* ext = nullptr); void presiona(float x) { pres = x; }
  int vocesVivas() const; std::atomic<float> pico{0};
  std::atomic<int> sobre{0};                             // 1 fuerza sin sobremuestreo
  double fsInterna() const { return fs; }
private:
  void bloque(); void voz(Voz&); void nodo(Voz&, int nodo, int k0, int n); Voz& libre(); void arranca(Voz&, int n, float vel, bool liga);
  inline float in(const Voz& z, int e, int k) const { int s = plan->src[(size_t)e]; if (s < 0) return 0; return z.buf[s][(k - at[e]) & (N - 1)] * (c0[e] + dc[e] * (float)k); }
  const uint8_t* at = nullptr; std::atomic<bool> hay{false};
  bool con(int e) const { return plan->src[(size_t)e] >= 0; }
  std::array<std::atomic<float>, NE> cant; float c0[NE]{}, dc[NE]{}, c1[NE]{};
  float vs[NP]{}, r0[NP]{}, r1[NP]{}; float rp(int p, int k) const { return r0[p] + (r1[p] - r0[p]) * (float)k * (1.f / N); }
  std::unique_ptr<Plan> plan, nuevo, viejo; std::mutex llave; float puerta = 1; 
  std::array<Voz, VOCES> vz; uint32_t reloj = 0; double fsH = 48000, fs = 96000; float ifs = 1 / 96000.f, invMs = 0; int os = 2;
  void secuencia(); void efectos(int bus, float* L, float* R, int n); Efectos fx[2]; double bpmH = 0, ppqH = 0, posS = 0; bool anda = false, nuevaPos = false, secAntes = false; float sb[8][N]{}, snota[4]{}, smeta[4]{}; std::atomic<float> pres{0}; float presS = 0, vibS = 0, exA[N]{}, exB[N]{}, exU = 0; int exi = 0; struct Camino { std::array<uint8_t, 192> i{}; int n = 1, vuelve = 0; float copia[49]{-1}; } cam[4]; void camino(int l, int L); int pV = 0, iVoc = 0, iGli = 0;
  int pSec = 0, pBan = 0, pEfe = 0, pEco = 0, iVib = 0;
  float mez[2][2][N]{}; float cola[4][64]{}; int cp = 0; float fir[48]{}; float fifo[4][N]{}, sfx[2][N]{}; int fi = N, fn = N;
  std::atomic<float> bend{0}, vib{0}; float vph = 0, vibAct = 0, bendS = 0; bool ped = false; std::vector<int> teclas; bool sostenidas[128]{};
  int iVol, iModo, iDes, iRue, iDin, iAbre, iDer;
};
}
