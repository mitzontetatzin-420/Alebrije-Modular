#pragma once
// De las medidas que manda el Ojo a gestos entre 0 y 1. Sin JUCE.
#include "Voz.h"
#include <atomic>
#include <mutex>
#include <string>
#include <vector>
namespace icp {
constexpr int F_MANO = 57, F_PAQUETE = 4 + 2 * F_MANO; constexpr float MARCA = 7301.f; constexpr int N_FORMA = 10;
struct Mano { bool hay = false; float xy[42]{}, forma[N_FORMA]{}, apertura = 1.8f, palma = .2f, ang = 0, y = .5f; float x9() const { return xy[18]; } float y9() const { return xy[19]; } };
struct Paquete { float asp = 1.333f, fps = 0, t = 0; Mano m[2];
  static bool lee(const float* f, int n, Paquete& p) { if (n != F_PAQUETE || f[0] != MARCA) return false; for (int i = 0; i < n; ++i) if (!std::isfinite(f[i]) || std::fabs(f[i]) > 1e7f) return false; p.asp = lim(f[1], .3f, 4.f); p.fps = f[2]; p.t = f[3];
    for (int k = 0; k < 2; ++k) { const float* q = f + 4 + k * F_MANO; auto& m = p.m[k]; m.hay = q[0] > .5f; std::copy(q + 1, q + 43, m.xy); std::copy(q + 43, q + 53, m.forma); m.apertura = q[53]; m.palma = std::max(.01f, q[54]); m.ang = q[55]; m.y = q[56]; } return true; } };
struct Pose { bool hay = false; int mano = 0; float vec[N_FORMA]{}; bool deFabrica = false; };   // de fabrica: solo compara los cinco dedos
struct PoseLista { const char* nombre; float dedos[5]; };
inline constexpr PoseLista POSES_LISTAS[4] = {{"Paz", {.1f, 1, 1, .1f, .1f}}, {"Cuernos", {.1f, 1, .1f, .1f, 1}}, {"Señalar", {.1f, 1, .1f, .1f, .1f}}, {"Pulgar arriba", {1, .1f, .1f, .1f, .1f}}};
struct Calib { float ab = 1.8f, ce = 1.f, base = .2f; };
class Manos {
public:
  std::atomic<float> vivo[N_GESTOS]{}; std::atomic<bool> vale[N_GESTOS]{}; std::atomic<int> ultima{-1}; std::atomic<bool> usaHilos{true}, usaDedos{false}, usaGolpe{false};
  struct Vista { Paquete p; bool hilos = false; bool abierto[5]{}; float energia = 0, tension = 0; } ; 
  Vista vista() const { std::lock_guard<std::mutex> l(cs); return v; }
  Calib calibracion(int k) const { std::lock_guard<std::mutex> l(cs); return cal[k]; } void ponCalibracion(int k, Calib c) { std::lock_guard<std::mutex> l(cs); cal[k] = c; }
  Pose pose(int i) const { std::lock_guard<std::mutex> l(cs); return poses[i]; } void ponPose(int i, const Pose& p) { std::lock_guard<std::mutex> l(cs); poses[i] = p; }
  void calibra() { std::lock_guard<std::mutex> l(cs); calT = 0; for (auto& a : muestras) a.clear(); aviso = 0; }
  void ensena(int i, int mano) { std::lock_guard<std::mutex> l(cs); ensI = i; ensMano = mano; ensT = 0; nEns = 0; std::fill(suma, suma + N_FORMA, 0.f); aviso = 0; }
  // Para la pantalla: qué se está grabando y cuánto falta
  struct Estado { int modo = 0; float falta = 0; int mano = 0; int aviso = 0; };   // modo: 0 nada, 1 abre, 2 puño, 3 pose en cuenta, 4 pose quieta
  Estado estado() const { std::lock_guard<std::mutex> l(cs); Estado e; e.aviso = aviso; if (calT >= 0) { e.modo = calT < 3 ? 1 : 2; e.falta = calT < 3 ? 3 - calT : 6 - calT; } else if (ensI >= 0) { e.modo = ensT < 3 ? 3 : 4; e.falta = 3 - ensT; e.mano = ensMano; } return e; }
  void perdido() { std::lock_guard<std::mutex> l(cs); for (auto& x : vale) x = false; v.p.m[0].hay = v.p.m[1].hay = false; v.hilos = false; cerca = casi = 0; calT = -1; ensI = -1; }
  void paso(const Paquete& p) {
    std::lock_guard<std::mutex> l(cs); const float dt = lim(p.t - v.p.t, .001f, .2f); reloj += dt; v.p = p;
    for (int k = 0; k < 2; ++k) { const auto& m = p.m[k]; const int b = k * 6; for (int i = 0; i < 6; ++i) vale[b + i] = m.hay; if (!m.hay) { pega[k].hay = false; continue; } const auto& c = cal[k];
      vivo[b + D_ALTURA] = lim((.85f - m.y9()) / .7f); const float ex = std::max({m.forma[1], m.forma[2], m.forma[3], m.forma[4]});   // el puño pide los cuatro dedos; la pinza pide los otros tres abiertos
      vivo[b + D_PUNO] = lim((c.ab - m.apertura) / std::max(.2f, c.ab - c.ce) * 1.15f - .08f) * lim((.92f - ex) / .4f); vivo[b + D_PINZA] = lim((.8f - m.forma[5] / .8f) / .6f) * lim((std::min(m.forma[2], m.forma[3]) - .4f) / .3f); vivo[b + D_GIRO] = lim((std::fabs(m.ang) - .45f) / .7f); vivo[b + D_CERCA] = lim((m.palma / c.base - .8f) / 1.1f); vivo[b + D_LADOS] = lim((.88f - m.x9()) / .76f); }
    const bool dos = p.m[0].hay && p.m[1].hay; vale[SEPARAR] = dos; if (dos) vivo[SEPARAR] = lim((std::hypot((p.m[0].x9() - p.m[1].x9()) * p.asp, p.m[0].y9() - p.m[1].y9()) - .2f) / .8f);
    calibrando(p, dt); ensenando(p, dt); hilos(p, dt);
    for (int i = 0; i < N_POSES; ++i) { vale[POSE1 + i] = poses[i].hay; if (!poses[i].hay) continue; const auto& m = p.m[poses[i].mano]; float x = 0; if (m.hay && !v.hilos && ensI < 0 && !(usaDedos && poses[i].mano == 1)) { const bool fa = poses[i].deFabrica; float d = 0; for (int q = 0; q < (fa ? 5 : N_FORMA); ++q) d = std::max(d, std::fabs(m.forma[q] - poses[i].vec[q])); x = fa ? lim((.7f - d) / .25f) : lim((.55f - d) / .35f); } vivo[POSE1 + i] = vivo[POSE1 + i] + .5f * (x - vivo[POSE1 + i]); }
    // Con hilos, las manos ya estan ocupadas: solo cuenta la altura
    if (v.hilos) { for (int b : {0, 6}) for (int q : {D_PUNO, D_PINZA, D_GIRO, D_CERCA, D_LADOS}) vivo[b + q] = 0; vivo[SEPARAR] = 0; }
    const bool dd = usaDedos && !v.hilos; vale[ACORDE] = usaDedos.load(); if (dd && p.m[1].hay) { int n = 0; for (int i = 0; i < 5; ++i) n += p.m[1].forma[i] > .5f; if (n != cand) { cand = n; tCand = 0; } else if ((tCand += dt) > .1f) vivo[ACORDE] = (float)n / 5; } else if (!dd) vivo[ACORDE] = 0;
    for (int k = 0; k < 2; ++k) { auto& g = pega[k]; vale[GOLPE_D + k] = usaGolpe.load(); if ((g.dura -= dt) <= 0) vivo[GOLPE_D + k] = 0; if (!usaGolpe || !p.m[k].hay || v.hilos) { g.hay = false; continue; } const float vel = g.hay ? (p.m[k].y - g.y) / dt : 0; g.desde += dt; if (vel < .4f) g.lista = true; if (vel > 1.5f && g.lista && g.desde > .16f) { g.lista = false; g.desde = 0; g.dura = .06f; vivo[GOLPE_D + k] = lim(vel / 4, .4f, 1.f); } g.y = p.m[k].y; g.hay = true; }
  }
private:
  void calibrando(const Paquete& p, float dt) {
    if (calT < 0) return; const float a = calT; calT += dt; for (int k = 0; k < 2; ++k) if (p.m[k].hay) { if (a > 1.8f && a < 3) muestras[k * 2].push_back({p.m[k].apertura, p.m[k].palma}); if (a > 4.8f && a < 6) muestras[k * 2 + 1].push_back({p.m[k].apertura, p.m[k].palma}); }
    if (calT < 6) return; calT = -1; int bien = 0; auto med = [](std::vector<std::array<float, 2>>& x, size_t i) { std::nth_element(x.begin(), x.begin() + (long)x.size() / 2, x.end(), [i](auto& a, auto& b) { return a[i] < b[i]; }); return x[x.size() / 2][i]; };
    for (int k = 0; k < 2; ++k) { auto &x = muestras[k * 2], &y = muestras[k * 2 + 1]; if (x.size() < 9 || y.size() < 9) continue; const float ab = med(x, 0), ce = med(y, 0); if (ab - ce > .3f) { cal[k] = {ab, ce, med(x, 1)}; ++bien; } } aviso = bien == 2 ? 1 : bien == 1 ? 2 : 3;
  }
  void ensenando(const Paquete& p, float dt) {
    if (ensI < 0) return; ensT += dt; if (ensT > 3 && p.m[ensMano].hay) { for (int i = 0; i < N_FORMA; ++i) suma[i] += p.m[ensMano].forma[i]; if (++nEns >= 12) { auto& q = poses[ensI]; q.hay = true; q.deFabrica = false; ultima = ensI; q.mano = ensMano; for (int i = 0; i < N_FORMA; ++i) q.vec[i] = suma[i] / (float)nEns; ensI = -1; aviso = 4; return; } } if (ensT > 7) { ensI = -1; aviso = 5; }
  }
  void suelta() { v.hilos = false; cerca = 0; vivo[HILOS] = 0; for (int i = 0; i < 5; ++i) { vivo[HILO1 + i] = 0; v.abierto[i] = false; } vivo[ENERGIA] = vivo[TENSION] = 0; v.tension = v.energia = 0; }
  void hilos(const Paquete& p, float dt) {
    const bool usa = usaHilos; for (int i = HILOS; i <= HILO5; ++i) vale[i] = usa; const auto &D = p.m[0], &I = p.m[1]; if (!usa) { if (v.hilos) suelta(); return; }
    if (!D.hay || !I.hay) { cerca = 0; if (casi > 0) casi += dt; if (v.hilos && (sinMano += dt) > .8f) suelta(); return; } sinMano = 0;
    static constexpr int Y[5] = {4, 8, 12, 16, 20}; auto dist = [&](int q) { return std::hypot((D.xy[q * 2] - I.xy[q * 2]) * p.asp, D.xy[q * 2 + 1] - I.xy[q * 2 + 1]); }; float s = 0, a[5]; int ab = 0; for (int i = 0; i < 5; ++i) { s += dist(Y[i]) * .2f; a[i] = std::min(D.forma[i], I.forma[i]); ab += a[i] > .5f; }
    if (!v.hilos) { const float pal = .5f * (D.palma + I.palma); const bool volvio = casi > .15f && casi < 1.5f; if (ab >= 3 && (volvio || std::min({s / pal, dist(4) / pal * 2.4f, dist(8) / pal * 2.4f}) < 1.3f)) { cerca += dt; if (volvio || cerca > .06f) { v.hilos = true; sep0 = sep = s; ym = .5f * (D.y9() + I.y9()); puno = 0; v.energia = v.tension = 0; } } else cerca = 0; casi = !v.hilos && s / pal < 1.8f ? .0001f : 0; if (!v.hilos) return; }
    const float y = .5f * (D.y9() + I.y9()), vel = lim((std::fabs(s - sep) + std::fabs(y - ym)) / dt / 1.2f * 1.08f - .08f); v.energia += (1 - std::exp(-dt * (vel > v.energia ? 30.f : 4.f))) * (vel - v.energia); { const float te = lim((s - sep0) / .85f), dif = te - v.tension; if (std::fabs(dif) > .012f) v.tension = te - (dif > 0 ? .012f : -.012f); if (te <= 0) v.tension = 0; } sep = s; ym = y;
    if (std::max({D.forma[1], D.forma[2], D.forma[3], D.forma[4]}) < .3f && std::max({I.forma[1], I.forma[2], I.forma[3], I.forma[4]}) < .3f) { if ((puno += dt) > .25f) { suelta(); return; } } else puno = 0;
    vivo[HILOS] = 1; vivo[TENSION] = v.tension; vivo[ENERGIA] = v.energia; for (int i = 0; i < 5; ++i) { v.abierto[i] = a[i] > (v.abierto[i] ? .35f : .6f); vivo[HILO1 + i] = v.abierto[i] ? 1.f : 0.f; }
  }
  mutable std::mutex cs; Vista v; Calib cal[2]; Pose poses[N_POSES]; float reloj = 0, cerca = 0, casi = 0, sinMano = 0, sep = 0, sep0 = 0, ym = 0, puno = 0, tCand = 0; int cand = -1; struct Pega { bool hay = false, lista = true; float y = 0, desde = 1, dura = 0; } pega[2];
  float calT = -1, ensT = 0, suma[N_FORMA]{}; int ensI = -1, ensMano = 0, nEns = 0, aviso = 0; std::vector<std::array<float, 2>> muestras[4];
};
}
