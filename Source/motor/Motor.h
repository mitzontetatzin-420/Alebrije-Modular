#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include "Registro.h"
namespace ale {
constexpr int VOCES = 16, NP = 160, NS = 80, NE = 80;
struct Plan {                                   // parche ya ordenado para tocarse
  struct Tramo { int ini, num; bool lazo; };
  std::vector<int> orden; std::vector<Tramo> tramos;
  std::array<int, NE> src{}; std::array<std::array<uint8_t, NE>, 40> atras{}; std::array<bool, NS> usada{}; bool sal[2]{};
};
std::unique_ptr<Plan> planea(const std::vector<Cable>&);
struct EnvS { int fase = 0; float y = 0; bool g = false; };
struct Svf { float a = 0, b = 0; };
struct Voz {
  bool viva = false, gate = false; int nota = 60; float vel = 1, tono = 60, meta = 60, pan = 0, desaf = 0; uint32_t edad = 0, semilla = 1;
  alignas(32) float buf[NS][N] {};
  float oph[9]{}, oder[9]{}, odt[9]{}; EnvS env[6], esal[2]; float lph[2]{}, lt[2]{}; float pk[4]{}, rlp = 0, rhp = 0; float aph = 1, av[2]{}, ay[2]{};
  float esc[3][4]{}; Svf svf[3][2]; Svf voc[3]; float vc[3][3]{}; float anph = 0, hx[2][4][2]{}, hy[2][4][2]{}, hd = 0, cph = 0;
};
class Motor {
public:
  Motor();
  void prepara(double fs);
  void pon(std::unique_ptr<Plan>);                       // desde la pantalla
  void cantidad(int e, float c) { cant[(size_t)e].store(c); }
  std::array<std::atomic<float>, NP> v;                  // perillas de 0 a 1
  void notaOn(int n, float vel); void notaOff(int n); void pedal(bool); void calla(); void rueda(float x) { bend = x; } void modula(float x) { vib = x; }
  void corre(float* L, float* R, int n);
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
  float mezL[N]{}, mezR[N]{}; float cola[2][64]{}; int cp = 0; float fir[48]{}; float fifo[2][N]{}; int fi = N, fn = N;
  float bend = 0, vib = 0, vph = 0, vibAct = 0, bendS = 0; bool ped = false; std::vector<int> teclas; bool sostenidas[128]{};
  int iVol, iModo, iDes, iRue, iDin, iAbre, iDer;
};
}
