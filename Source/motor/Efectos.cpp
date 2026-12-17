// Secuenciador y efectos: son uno solo para todas las voces.
#include <algorithm>
#include <cmath>
#include "Motor.h"
namespace ale {
static inline float lim(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float th(float x) { x = lim(x, -3, 3); float q = x * x; return x * (27 + q) / (27 + 9 * q); }
static constexpr float PI = 3.14159265f;
// Arma el recorrido de una linea: cada paso se repite lo que diga y luego sigue o salta
void Motor::camino(int l, int L) {
  Camino& C = cam[l]; bool igual = C.copia[48] == (float)L; for (int i = 0; i < 48; ++i) { float a = v[(size_t)(pV + l * 48 + i)].load(std::memory_order_relaxed); if (C.copia[i] != a) { C.copia[i] = a; igual = false; } } if (igual) return; C.copia[48] = (float)L;
  int visto[24]; for (int& x : visto) x = -1; int i = 0; C.n = 0; while (visto[i] < 0) { visto[i] = C.n; int r = 1 + (int)(C.copia[i * 2] * 7 + .5f), s = (int)(C.copia[i * 2 + 1] * 24 + .5f); for (int k = 0; k < r && C.n < 192; ++k) C.i[(size_t)C.n++] = (uint8_t)i; i = s && s <= L ? s - 1 : (i + 1) % L; } C.vuelve = visto[i];
}
void Motor::secuencia() {
  static const double LP[6] = {1, .5, 1.0 / 3, .25, 1.0 / 6, .125}; const int p = pSec; double bpm = bpmH > 0 ? bpmH : r1[p + 2]; bpmUI.store((float)bpm, std::memory_order_relaxed);
  bool on = r1[p] > .5f; if (!on) { if (secAntes) for (int l = 0; l < 4; ++l) { pasoUI[(size_t)l] = -1; for (int k = 0; k < N; ++k) sb[l * 2 + 1][k] = 0; } secAntes = false; return; }
  double lp = LP[(int)r1[p + 1]]; if (nuevaPos) { posS = ppqH / lp; nuevaPos = false; } if (!secAntes && !anda) posS = 0; secAntes = true;
  double inc = bpm / 60 / fs / lp; float sw = r1[p + 3], gp = r1[p + 4]; float ks[4]; for (int l = 0; l < 4; ++l) { float s = r1[p + 5 + l * 27 + 2]; ks[l] = s > .0015f ? 1 - std::exp(-ifs * 4 / s) : 1; }
  for (int l = 0; l < 4; ++l) { static const int LA[4] = {8, 12, 16, 24}; camino(l, LA[(int)r1[p + 5 + l * 27]]); }
  for (int k = 0; k < N; ++k) {
    double q = posS + inc * k; long n = (long)std::floor(q); float f = (float)(q - (double)n); if (n < 0) { n = 0; f = 0; }
    if (n & 1) { if (f < sw) { --n; f = (1 + f) / (1 + sw); } else f = (f - sw) / (1 - sw); } else f = f / (1 + sw);
    for (int l = 0; l < 4; ++l) {
      const int b = p + 5 + l * 27; const Camino& C = cam[l]; int L = C.n, r = (int)r1[b + 1], i; if (r == 0) i = n < L ? (int)n : C.vuelve + (int)((n - C.vuelve) % (L - C.vuelve)); else if (r == 1) i = L - 1 - (int)(n % L); else if (r == 2) { int m = std::max(1, 2 * L - 2), c = (int)(n % m); i = c < L ? c : 2 * L - 2 - c; } else { uint32_t h = (uint32_t)n * 2654435761u + (uint32_t)l * 40503u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; i = (int)(h % (uint32_t)L); } i = C.i[(size_t)i];
      float x = v[(size_t)(b + 3 + i)].load(std::memory_order_relaxed) * 25; int s = (int)std::ceil(x - .001f) - 1; if (s >= 0) smeta[l] = (float)s / 48; snota[l] += (smeta[l] - snota[l]) * ks[l]; sb[l * 2][k] = snota[l]; sb[l * 2 + 1][k] = s >= 0 && f < gp ? 1.f : 0.f; if (k == 0) pasoUI[(size_t)l].store(i, std::memory_order_relaxed);
    }
  }
  posS += inc * N;
}
void Motor::efectos(int b, float* L, float* R, int n) {
  Efectos& e = fx[b]; float* c[2] = {L, R}; const float f1 = (float)(1 / fsH);
  if (r1[pBan + 16 + b] > .5f) {
    static const float FB[14] = {80, 125, 175, 250, 350, 500, 700, 1000, 1400, 2000, 2800, 4000, 5600, 12000}; float an = r1[pBan + 14]; bool cam = e.ant[14] != an;
    for (int i = 0; i < 14; ++i) { float g = r1[pBan + i]; Biq& q = e.banco[i]; if (cam || e.ant[i] != g) { e.ant[i] = g; float A = std::pow(10.f, g / 40), w = 2 * PI * std::min(FB[i], (float)fsH * .45f) * f1, cw = std::cos(w), Q = .7f + an * an * 9, al = std::sin(w) / (2 * (i == 0 || i == 13 ? .8f : Q)), a0; if (i == 0 || i == 13) { float t = 2 * std::sqrt(A) * al, s = i ? -1.f : 1.f; a0 = (A + 1) + s * (A - 1) * cw + t; q.b0 = A * ((A + 1) - s * (A - 1) * cw + t) / a0; q.b1 = s * 2 * A * ((A - 1) - s * (A + 1) * cw) / a0; q.b2 = A * ((A + 1) - s * (A - 1) * cw - t) / a0; q.a1 = -s * 2 * ((A - 1) + s * (A + 1) * cw) / a0; q.a2 = ((A + 1) + s * (A - 1) * cw - t) / a0; } else { a0 = 1 + al / A; q.b0 = (1 + al * A) / a0; q.b1 = q.a1 = -2 * cw / a0; q.b2 = (1 - al * A) / a0; q.a2 = (1 - al / A) / a0; } }
      if (std::fabs(g) < .01f && std::fabs(q.y1[0]) + std::fabs(q.y1[1]) < 1e-9f) continue;
      for (int h = 0; h < 2; ++h) for (int k = 0; k < n; ++k) { float x = c[h][k], y = q.b0 * x + q.b1 * q.x1[h] + q.b2 * q.x2[h] - q.a1 * q.y1[h] - q.a2 * q.y2[h]; q.x2[h] = q.x1[h]; q.x1[h] = x; q.y2[h] = q.y1[h]; q.y1[h] = y; c[h][k] = y; } }
    e.ant[14] = an; float g = std::pow(10.f, r1[pBan + 15] / 20); if (g != 1) for (int h = 0; h < 2; ++h) for (int k = 0; k < n; ++k) c[h][k] *= g;
  }
  const int m1 = (int)e.cor.size() / 2 - 1; float mx = r1[pEfe + 4];
  if (r1[pEfe + 8 + b] > .5f && mx > .0005f) {
    float fo = r1[pEfe + 2], an = r1[pEfe + 3]; int cl = (int)r1[pEfe + 5]; static const int NV[3] = {1, 2, 4};
    for (int k = 0; k < n; ++k) {
      e.lfo += r1[pEfe + 1] * f1; e.lfo -= std::floor(e.lfo);
      if (r1[pEfe] < .5f) { int nv = NV[cl]; e.cor[(size_t)e.ci * 2] = c[0][k]; e.cor[(size_t)e.ci * 2 + 1] = c[1][k]; float o[2]{}; for (int h = 0; h < 2; ++h) for (int j = 0; j < nv; ++j) { float ph = e.lfo * (j & 1 ? 1.13f : 1) + (float)j * .37f + (h ? .25f * an : 0); float d = ((7.f + 3.1f * (float)j) + std::sin(2 * PI * ph) * fo * 4.5f) * .001f * (float)fsH; int di = (int)d; float fr = d - (float)di; auto s = [&](int a) { return e.cor[(size_t)((e.ci - di - a) & m1) * 2 + (size_t)h]; }; float y0 = s(-1), y1 = s(0), y2 = s(1), y3 = s(2); float a1 = .5f * (y2 - y0), a2 = y0 - 2.5f * y1 + 2 * y2 - .5f * y3, a3 = .5f * (y3 - y0) + 1.5f * (y1 - y2); o[h] += ((a3 * fr + a2) * fr + a1) * fr + y1; }
        e.ci = (e.ci + 1) & m1; float ga = nv == 1 ? 1.f : nv == 2 ? .75f : .55f; for (int h = 0; h < 2; ++h) c[h][k] = c[h][k] * (1 - mx * .5f) + o[h] * ga * mx * .85f; }
      else { int ns = r1[pEfe + 6] > .5f ? 12 : 6; for (int h = 0; h < 2; ++h) { float ph = e.lfo + (h ? .5f * an : 0), oc = std::sin(2 * PI * ph) * fo * 2.2f, t = std::tan(PI * std::min(.45f, 700 * std::exp2(oc) * f1)), a = (t - 1) / (t + 1), x = c[h][k] + e.fb[h] * r1[pEfe + 7]; x = th(x * .5f) * 2; float y = x; for (int j = 0; j < ns; ++j) { float w = y - a * e.ap[h][j]; y = a * w + e.ap[h][j]; e.ap[h][j] = w; } e.fb[h] = y; c[h][k] += (y - c[h][k] * .0f) * mx - c[h][k] * mx * .3f; } }
    }
  }
  float me = r1[pEco + 3]; bool ec = r1[pEco + 7 + b] > .5f && me > .0005f; const int m2 = (int)e.eco[0].size() - 1;
  if (ec) {
    static const float DV[10] = {.125f, 1.f / 6, .25f, 1.f / 3, .375f, .5f, 2.f / 3, .75f, 1, 1.5f}; float meta[2]; for (int h = 0; h < 2; ++h) { float t = r1[pEco + h]; if (r1[pEco + 6] > .5f) { int i = (int)lim(std::log(t / .02f) / std::log(100.f) * 9.99f, 0, 9); t = DV[i] * 60 / bpmUI.load(std::memory_order_relaxed); } meta[h] = lim(t * (float)fsH, 8, (float)m2 - 4); if (e.tz[h] == 0) e.tz[h] = meta[h]; }
    float kt = 1 - std::exp(-f1 / .12f), g = 1 - std::exp(-2 * PI * r1[pEco + 5] * f1), fb = r1[pEco + 2] * 1.02f, cr = r1[pEco + 4];
    for (int k = 0; k < n; ++k) { float y[2]; for (int h = 0; h < 2; ++h) { e.tz[h] += (meta[h] - e.tz[h]) * kt; float d = e.tz[h]; int di = (int)d; float fr = d - (float)di; float a = e.eco[h][(size_t)((e.ei - di) & m2)], q = e.eco[h][(size_t)((e.ei - di - 1) & m2)]; y[h] = a + (q - a) * fr; }
      for (int h = 0; h < 2; ++h) { float r = y[h] * (1 - cr) + y[1 - h] * cr; e.tono[h] += (r - e.tono[h]) * g; e.eco[h][(size_t)e.ei] = 1.5f * th((c[h][k] + e.tono[h] * fb) / 1.5f); c[h][k] = c[h][k] * (1 - me * .35f) + y[h] * me; } e.ei = (e.ei + 1) & m2; }
  }
}
}
