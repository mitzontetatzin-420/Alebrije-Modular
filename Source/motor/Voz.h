#pragma once
// Una voz con dos capas. Cada capa puede ser cualquiera de los seis estilos.
#include "Tablas.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
namespace icp {
constexpr float PI2 = 6.28318530718f;
inline float lim(float v, float a = 0.f, float b = 1.f) { return v < a ? a : v > b ? b : v; }
inline float seno(float f) { f -= std::floor(f); f = f * 2 - 1; const float y = -4 * f * (1 - std::fabs(f)); return y * (.775f + .225f * std::fabs(y)); }  // f = vueltas
inline float sat(float x) { x = lim(x, -3.f, 3.f); return x * (27 + x * x) / (27 + 9 * x * x); }
struct Azar { uint32_t s = 22222; float operator()() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(int32_t)s * 4.6566e-10f; } };
inline float blep(float t, float dt) { if (t < dt) { t /= dt; return t + t - t * t - 1; } if (t > 1 - dt) { t = (t - 1) / dt; return t * t + t + t + 1; } return 0; }
inline float sierra(float& f, float dt) { f += dt; if (f >= 1) f -= 1; return 2 * f - 1 - blep(f, dt); }
constexpr int BLOQUE = 16;
struct Linea {  // retardo con lectura fraccionaria de cuatro puntos
  static constexpr int N = 8192; float b[N]{}; int w = 0;
  void pon(float x) { b[w] = x; w = (w + 1) & (N - 1); }
  float lee(float d) const { const int i = (int)d; const float f = d - (float)i; auto q = [&](int k) { return b[(w - k) & (N - 1)]; };
    const float a = q(i), c = q(i + 1), m = q(i - 1), z = q(i + 2); const float c1 = .5f * (c - m), c2 = m - 2.5f * a + 2 * c - .5f * z, c3 = .5f * (z - m) + 1.5f * (a - c); return ((c3 * f + c2) * f + c1) * f + a; }
  void limpia() { std::memset(b, 0, sizeof b); }
};
struct Svf { float a = 0, b = 0, g = .1f, k = 1, d = 1; void pon(float hz, float sr, float q) { g = std::tan(3.14159265f * std::min(hz, sr * .45f) / sr); k = 1 / q; d = 1 / (1 + g * (g + k)); }
  float bp(float x) { const float v1 = (a + g * (x - b)) * d, v2 = b + g * v1; a = 2 * v1 - a; b = 2 * v2 - b; return v1 * k; }
  float lp(float x) { const float v1 = (a + g * (x - b)) * d, v2 = b + g * v1; a = 2 * v1 - a; b = 2 * v2 - b; return v2; } };
struct Mando { float brillo, energia, tension, caida, desafine, sosten, vel; };   // lo que mueve a una capa, una vez por bloque

struct Capa {
  int estilo = 0, pide = 0; float fund = 0; float sr = 48000; Azar az; Linea L1, L2; float lp1 = 0, lp2 = 0, ap = 0, dc = 0, dcx = 0, exc = 0, pega = 0, arco = 0; int nexc = 0;
  float f[6]{}, env = 0; float lad[4]{}; Svf s1, s2, s3;
  void prepara(float r, uint32_t semilla) { sr = r; az.s = semilla | 1; limpia(); }
  void limpia() { L1.limpia(); L2.limpia(); lp1 = lp2 = ap = dc = dcx = exc = env = arco = 0; nexc = 0; for (auto& x : lad) x = 0; for (int i = 0; i < 6; ++i) f[i] = .5f + .5f * az(); s1 = s2 = s3 = {}; }
  void pulsa(float v, float hz) { env = 1; pega = v; nexc = (int)(sr / hz); }
  // Suma n muestras en y. puerta = envolvente de la nota (0 a 1)
  void corre(float* y, int n, float hz, float g0, float g1, bool abierta, const Mando& m) {
    if (pide != estilo) { fund -= .12f; if (fund <= 0) { fund = 0; estilo = pide; limpia(); if (abierta) pulsa(m.vel, hz); } } else if (fund < 1) fund = std::min(1.f, fund + .12f);
    if (fund <= 0) return;
    const float dg = (g1 - g0) / (float)n; float g = g0; const float dt = hz / sr;
    switch (estilo) {
      case 0: {  // cuerda pulsada: el golpe da vueltas por un retardo afinado
        const float a = .06f + (1 - m.brillo) * .62f, t60 = abierta ? .4f * std::pow(30.f, m.caida) : .25f, fb = std::pow(10.f, -3.f / (t60 * hz)), d = std::max(3.f, sr / hz - a / (1 - a)); const float nivel = 5.6f * std::pow(hz / 150.f, .14f);
        const float roce = m.energia * .035f * (.3f + m.sosten), ka = .15f + .8f * m.brillo;
        for (int i = 0; i < n; ++i) { float e = 0; if (nexc > 0) { --nexc; exc += ka * (az() - exc); e = exc * pega * .9f; } e += az() * roce;
          const float o = L1.lee(d); lp1 = (1 - a) * o + a * lp1; L1.pon(sat(lp1 * fb + e)); dc = o - dcx + .995f * dc; dcx = o; g += dg; y[i] += dc * nivel * fund * std::min(1.f, g * 3 + (abierta ? .4f : 0.f)); }
        break; }
      case 1: {  // cuerda frotada: el arco se pega y se suelta en un punto de la cuerda
        const float a = .25f + (1 - m.brillo) * .4f, tot = std::max(12.f, sr / hz - a / (1 - a) + .1f), beta = .127f + .06f * (1 - m.brillo), db = std::max(2.f, tot * beta), dn = tot - db; const float vel = .05f + .16f * lim(.45f * m.sosten + .75f * m.energia + .5f * env * pega);
        const float pend = 4.6f - 2.4f * lim(m.energia); s1.pon(280, sr, 1.6f); s2.pon(620, sr, 2.2f); s3.pon(2300, sr, 1.2f); const float baja = std::exp(-1.f / (sr * .25f));
        for (int i = 0; i < n; ++i) { env *= baja; g += dg; arco += .002f * (g * vel - arco); const float pb = L2.lee(db), pn = L1.lee(dn); lp1 = (1 - a) * pb * .97f + a * lp1; const float rb = -lp1, rn = -pn * .995f, dv = arco - (rb + rn);
          float t = std::fabs((dv + .001f) * pend) + .75f; t *= t; t = std::min(1.f, 1 / (t * t)); const float nv = arco > .002f ? dv * t : 0; L1.pon(rb + nv); L2.pon(rn + nv);
          const float o = pb; dc = o - dcx + .995f * dc; dcx = o; y[i] += (dc * 1.5f + s1.bp(dc) * 2.2f + s2.bp(dc) * 1.6f + s3.bp(dc) * 1.2f) * .85f * fund * std::min(1.f, g * 4); }
        break; }
      case 2: {  // sierras gordas, sub y filtro de escalera
        const float dd = .0004f + m.desafine * .012f, baja = std::exp(-(float)n / (sr * (.08f + 1.6f * m.caida))); env *= baja; const float abre = .18f + .45f * m.brillo + .28f * m.tension + .25f * m.energia + .35f * env * pega;
        const float fc = std::min(sr * .4f, 55.f * std::pow(200.f, lim(abre))), k = 1.6f, gg = 1 - std::exp(-PI2 * fc / sr), niv = .30f + .35f * env * pega + .25f * m.energia;
        for (int i = 0; i < n; ++i) { float x = sierra(f[0], dt) + sierra(f[1], dt * (1 + dd)) + sierra(f[2], dt * (1 - dd)); f[3] += dt * .5f; if (f[3] >= 1) f[3] -= 1; x = x * .42f + seno(f[3]) * .9f; const float in = sat(x * 1.3f - k * lad[3]);
          lad[0] += gg * (in - lad[0]); lad[1] += gg * (sat(lad[0]) - lad[1]); lad[2] += gg * (lad[1] - lad[2]); lad[3] += gg * (lad[2] - lad[3]); g += dg; y[i] += lad[3] * niv * 1.7f * g * fund; }
        break; }
      case 3: {  // dos pares FM
        env *= std::exp(-(float)n / (sr * (.15f + 3.f * m.caida))); const float ind = (.05f + .55f * m.brillo) * (.25f + .75f * env) + .28f * m.tension + .15f * m.energia, niv = .30f * m.sosten * (.35f + .65f * m.energia) + .42f * env * pega, dd = 1 + m.desafine * .004f;
        for (int i = 0; i < n; ++i) { f[0] += dt; f[1] += dt * 7.003f; f[2] += dt * dd * 2; f[3] += dt * 1.0007f; for (int q = 0; q < 4; ++q) f[q] -= std::floor(f[q]); g += dg; y[i] += (seno(f[0] + ind * .3f * seno(f[1])) + .55f * seno(f[2] + ind * .35f * seno(f[3]))) * niv * g * fund; }
        break; }
      case 4: {  // coro: sierras y aire por formantes que cambian de vocal al estirar
        const float v = m.tension, dd = .002f + m.desafine * .008f; s1.pon(700 - 400 * v, sr, 7); s2.pon(1100 + 1150 * v, sr, 9); s3.pon(2500 + 500 * v, sr, 9); env *= std::exp(-(float)n / (sr * .8f)); const float aire = .10f + .5f * m.energia, niv = (.45f + .35f * m.energia + .2f * env * pega) * std::sqrt(330.f / (hz + 60.f)), br = .3f + m.brillo;
        for (int i = 0; i < n; ++i) { const float x = (sierra(f[0], dt) + sierra(f[1], dt * (1 + dd)) + sierra(f[2], dt * (1 - dd))) * .33f + az() * aire * .35f; lp1 += .15f * (x - lp1); g += dg; y[i] += (s1.bp(x) * 1.5f + s2.bp(x) * br + s3.bp(x) * br * .6f + lp1 * .25f) * niv * 1.5f * g * fund; }
        break; }
      default: {  // parciales que no son armónicos, doblados al moverse
        static constexpr float r[6] = {1, 1.483f, 2.007f, 2.741f, 3.767f, 5.133f}; env *= std::exp(-(float)n / (sr * (.1f + 2.2f * m.caida))); const float dob = 1 + 2.6f * m.energia + 1.8f * m.tension, niv = .26f * m.sosten * (.3f + .7f * m.energia) + .42f * env * pega; float am[6]; for (int q = 0; q < 6; ++q) am[q] = std::pow(.45f + .5f * m.brillo, (float)q) * (r[q] * hz < sr * .45f ? .55f : 0.f);
        for (int i = 0; i < n; ++i) { float x = 0; for (int q = 0; q < 6; ++q) { f[q] += dt * r[q]; if (f[q] >= 1) f[q] -= 1; x += am[q] * seno(f[q]); } g += dg; lp1 += .5f * (seno(x * dob * .25f) - lp1); y[i] += lp1 * niv * 1.5f * g * fund; }
      }
    }
  }
};
struct Voz {
  Capa a, b; float hz = 220, hzDest = 220, g = 0, vel = .8f, sr = 48000; bool abierta = false, viva = false; int nota = -1; uint32_t edad = 0; float pan = 0;
  void prepara(float r, uint32_t s) { sr = r; a.prepara(r, s * 7919 + 1); b.prepara(r, s * 104729 + 3); g = 0; viva = abierta = false; nota = -1; }
  void abre(float h, float v, bool salta = true) { hzDest = h; if (salta || !viva) hz = h; if (!viva) { a.limpia(); b.limpia(); a.estilo = a.pide; b.estilo = b.pide; } vel = v; abierta = viva = true; a.pulsa(v, hz); b.pulsa(v, hz); }
  void cierra() { abierta = false; }
  void corre(float* L, float* R, int n, float mul, float gA, float gB, float at, float re, const Mando& m0, float escala) {
    if (!viva) return;
    float y[BLOQUE]{}, z[BLOQUE]{}; hz += .35f * (hzDest - hz); const float h = lim(hz * mul, 20.f, sr * .24f), g0 = g;
    g += (abierta ? at : re) * ((abierta ? 1.f : 0.f) - g); Mando m = m0; m.vel = vel;
    if (gA > .001f) a.corre(y, n, h, g0, g, abierta, m);
    if (gB > .001f) b.corre(z, n, h, g0, g, abierta, m);
    const float l = escala * std::sqrt(.5f * (1 - pan)) * 1.414f, r = escala * std::sqrt(.5f * (1 + pan)) * 1.414f;
    for (int i = 0; i < n; ++i) { const float x = y[i] * gA + z[i] * gB; L[i] += x * l; R[i] += x * r; }
    if (!abierta && g < .0004f) { viva = false; g = 0; nota = -1; }
  }
};
}
