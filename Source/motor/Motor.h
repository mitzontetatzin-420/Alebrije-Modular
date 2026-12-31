#pragma once
#include "Voz.h"
#include <atomic>
#include <vector>
namespace icp {
struct Efectos {
  float sr = 48000; std::vector<float> dl, dr; int w = 0; float tl = 12000; Svf fl, fr, tdl, tdr; std::vector<float> rv[8]; int rw[8]{}; float rl[8]{}; float lfo = 0, hold = 0, gan = 1; Azar az;
  static constexpr float LARGOS[8] = {.0297f, .0371f, .0411f, .0437f, .0531f, .0597f, .0673f, .0739f};
  void prepara(float r) { sr = r; dl.assign((size_t)(r * 2.1f), 0); dr = dl; w = 0; for (int i = 0; i < 8; ++i) { rv[i].assign((size_t)(r * LARGOS[i] * 1.6f) + 64, 0); rw[i] = 0; rl[i] = 0; } fl = fr = tdl = tdr = {}; tdl.pon(3200, r, .7f); tdr = tdl; gan = 1; hold = 0; }
  // p = perillas ya moduladas
  void corre(float* L, float* R, int n, const float* p, float tiempo) {
    const float dr0 = p[DRIVE], pre = 1 + dr0 * dr0 * 26, post = 1 / std::pow(pre, .62f); const float hz = 45 * std::pow(420.f, p[FILTRO]), q = .6f + p[RESO] * p[RESO] * 14; fl.pon(hz, sr, q); fr.pon(hz, sr, q); const float qc = 1 / std::sqrt(std::max(1.f, q * .8f));
    const float vien = p[VIENTO] * p[VIENTO] * .35f, envd = p[DELAY] * .8f, fb = p[DELAYFB] * .88f, envr = p[REVERB] * .7f; const bool cong = p[CONGELAR] > .5f; hold += .02f * ((cong ? 1.f : 0.f) - hold);
    const float dest = lim(tiempo, .02f, 2.f) * sr; const float t60 = .5f + p[REVTAM] * p[REVTAM] * 9, tam = .55f + .95f * p[REVTAM]; float gr[8], tr[8]; for (int i = 0; i < 8; ++i) { tr[i] = LARGOS[i] * tam * sr; gr[i] = std::pow(10.f, -3 * LARGOS[i] * tam / t60); gr[i] += hold * (.9997f - gr[i]); } const float am = .62f - .2f * p[REVTAM], damp = am + hold * (.995f - am), vol = p[VOLUMEN] * p[VOLUMEN] * 1.5f; const int N = (int)dl.size();
    for (int i = 0; i < n; ++i) {
      float l = L[i], r = R[i]; if (vien > 0) { l += az() * vien; r += az() * vien; } l = sat(l * pre) * post; r = sat(r * pre) * post; l = fl.lp(l) * qc; r = fr.lp(r) * qc;
      tl += .0004f * (dest - tl); auto lee = [&](const std::vector<float>& b) { float x = (float)w - tl; if (x < 0) x += (float)N; const int k = (int)x; const float f = x - (float)k; return b[(size_t)k] + f * (b[(size_t)((k + 1) % N)] - b[(size_t)k]); };
      const float el = lee(dl), er = lee(dr); dl[(size_t)w] = tdl.lp((l + r) * .5f + er * fb); dr[(size_t)w] = tdr.lp(el); if (++w >= N) w = 0;
      const float al = l + el * envd, ar = r + er * envd; float s[8], sum = 0; for (int k = 0; k < 8; ++k) { auto& b = rv[k]; const int M = (int)b.size(); float x = (float)rw[k] - tr[k] - 6 * seno(lfo + (float)k * .13f); if (x < 0) x += (float)M; const int j = (int)x; const float f = x - (float)j, o = b[(size_t)j] + f * (b[(size_t)((j + 1) % M)] - b[(size_t)j]); rl[k] += damp * (o - rl[k]); s[k] = rl[k] * gr[k]; sum += s[k]; }
      sum *= .25f; const float ent = (1 - hold) * .35f; for (int k = 0; k < 8; ++k) { rv[k][(size_t)rw[k]] = s[k] - sum + ((k & 1) ? ar : al) * ent; if (++rw[k] >= (int)rv[k].size()) rw[k] = 0; }
      lfo += .37f / sr; if (lfo >= 1) lfo -= 1; const float er2 = std::max(envr, hold * .6f);
      l = (al + (s[0] + s[2] - s[4] + s[6]) * er2) * vol; r = (ar + (s[1] - s[3] + s[5] + s[7]) * er2) * vol;
      const float pico = std::max(std::fabs(l), std::fabs(r)), des = pico > .89f ? .89f / pico : 1.f; gan += (des < gan ? .25f : .00006f) * (des - gan); L[i] = lim(l * gan, -.98f, .98f); R[i] = lim(r * gan, -.98f, .98f);
    }
  }
};
struct Tambor { float sr = 48000, t = 9, f = 0, v = 0, lp = 0; bool bombo = true; Svf s; Azar az; void prepara(float r, bool b) { sr = r; bombo = b; t = 9; s.pon(1700, r, 1.2f); } void pega(float x) { t = 0; f = 0; v = x; }
  void corre(float* L, float* R, int n) { if (t > .6f) return; for (int i = 0; i < n; ++i) { float x; if (bombo) { f += (44 + 130 * std::exp(-t * 32)) / sr; x = seno(f) * std::exp(-t * 7) * 1.1f + az() * std::exp(-t * 300) * .3f; } else { const float e = std::exp(-t * 18) + .8f * std::exp(-std::fmod(t, .011f) * 260) * (t < .033f ? 1.f : 0.f); x = s.bp(az()) * e * 1.6f; } L[i] += x * v; R[i] += x * v; t += 1 / sr; } } };

class Motor {
public:
  // Lo que escribe el plugin en cada bloque
  float perilla[N_PERILLAS]{}; int estiloA = 0, estiloB = 2, raiz = 2, escala = 0, octava = 0, acomodo = 0, modoMidi = 0; float estira = 2, velVib = 5.6f, velTrem = 6, tiempoDelay = .36f; float gesto[N_GESTOS]{}; Mapa mapa{};
  float mod[N_PERILLAS]{};                         // valor final de cada perilla (para la pantalla)
  std::atomic<float> nivelHilo[5]{}; std::atomic<int> notaVista[5]{};
  void prepara(double r) { sr = (float)r; for (int i = 0; i < 5; ++i) { cu[i].prepara(sr, (uint32_t)i + 1); cu[i].pan = -.6f + .3f * (float)i; est[i] = false; } for (int i = 0; i < 8; ++i) { vz[i].prepara(sr, (uint32_t)i + 11); vz[i].pan = (i & 1) ? .25f : -.25f; } fx.prepara(sr); tb[0].prepara(sr, true); tb[1].prepara(sr, false); for (int i = 0; i < N_PERILLAS; ++i) mod[i] = perilla[i]; for (int i = 0; i < N_GESTOS; ++i) gs[i] = gesto[i]; fv = ft = 0; res = 0; ped = false; nAf = 0; pega[0] = pega[1] = false; }
  void notaOn(int n, float v) { if (modoMidi == 1) { sost[n] = true; afina(); return; } Voz* m = nullptr; for (auto& x : vz) if (x.viva && x.nota == n) m = &x; if (!m) for (auto& x : vz) if (!x.viva) { m = &x; break; } if (!m) for (auto& x : vz) if (!m || (m->abierta && !x.abierta) || (m->abierta == x.abierta && x.edad < m->edad)) m = &x; ponCapas(*m); m->abre(hzDe(n), .25f + .75f * v); m->nota = n; m->edad = ++reloj; }
  void notaOff(int n) { if (modoMidi == 1) { sost[n] = false; afina(); return; } for (auto& x : vz) if (x.nota == n) { if (ped) ret[n] = true; else x.cierra(); } }
  void pedal(bool p) { ped = p; if (!p) for (auto& x : vz) if (x.nota >= 0 && ret[x.nota]) { x.cierra(); ret[x.nota] = false; } }
  void rueda(float x) { bend = x * 2; }
  void calla() { for (auto& x : vz) x.cierra(); for (auto& x : cu) x.cierra(); for (auto& e : est) e = false; for (auto& s : sost) s = false; for (auto& r : ret) r = false; }
  int notaHilo(int i) const { if (modoMidi == 1 && nAf > 0) return af[i % nAf] + 12 * (i / nAf); static constexpr int AB[5] = {0, 4, 7, 9, 11}, CO[5] = {0, 1, 2, 3, 4}, GA[6] = {0, 0, 5, 2, 6, 3}; const int n = GRADOS[escala][0]; int g = acomodo == 0 ? (n == 5 ? AB[i] * 5 / 7 + (i == 3) : AB[i]) : CO[i]; if (gs[HILOS] < .5f && acorde > 0) g += GA[acorde] * n / 7 - (GA[acorde] > 3 ? n : 0); int o = 0; while (g < 0) { g += n; o -= 12; } return 48 + raiz + 12 * octava + o + notaGrado(escala, g); }
  void corre(float* L, float* R, int n) { while (n > 0) { if (res == 0) { bloque(); res = BLOQUE; } const int k = std::min(n, res); std::memcpy(L, bl + BLOQUE - res, sizeof(float) * (size_t)k); std::memcpy(R, br + BLOQUE - res, sizeof(float) * (size_t)k); L += k; R += k; n -= k; res -= k; } }
  int vivas() const { int n = 0; for (auto& x : vz) n += x.viva; for (auto& x : cu) n += x.viva; return n; }
private:
  static float hzDe(int n) { return 440 * std::exp2((float)(n - 69) / 12.f); }
  void ponCapas(Voz& v) { v.a.pide = estiloA; v.b.pide = estiloB; }
  void afina() { int k = 0; int t[5]; for (int i = 0; i < 128 && k < 5; ++i) if (sost[i]) t[k++] = i; if (k) { nAf = k; std::copy(t, t + k, af); } }   // al soltar, los hilos guardan la última afinación
  void bloque() {
    const float k = 1 - std::exp(-(float)BLOQUE / (sr * .008f)); const float kt = 1 - std::exp(-(float)BLOQUE / (sr * .04f)); for (int i = 0; i < N_GESTOS; ++i) gs[i] += (i == TENSION ? kt : k) * (gesto[i] - gs[i]);
    float obj[N_PERILLAS]; for (int i = 0; i < N_PERILLAS; ++i) obj[i] = perilla[i]; for (int s = 0; s < N_FUENTES; ++s) for (auto& r : mapa[(size_t)s]) if (r.destino >= 0 && r.destino < N_PERILLAS) obj[r.destino] += r.cant * gs[s]; for (int i = 0; i < N_PERILLAS; ++i) mod[i] += k * (lim(obj[i]) - mod[i]);
    const bool hil = gesto[HILOS] > .5f; const int ac = (int)std::lround(gesto[ACORDE] * 5); const bool cambia = ac != acorde; acorde = ac;
    for (int d = 0; d < 2; ++d) { const float v = gesto[GOLPE_D + d]; if (v > .05f && !pega[d]) tb[d].pega(.35f + .65f * v); pega[d] = v > .05f; }
    float mezcla[2] = {std::cos(mod[MEZCLA] * 1.5707963f), std::sin(mod[MEZCLA] * 1.5707963f)}; const float at = 1 - std::exp(-(float)BLOQUE / (sr * (.0015f + .9f * mod[ATAQUE] * mod[ATAQUE]))), re = 1 - std::exp(-(float)BLOQUE / (sr * (.012f + 1.2f * mod[RELAJA] * mod[RELAJA])));
    fv += velVib * BLOQUE / sr; fv -= std::floor(fv); ft += velTrem * BLOQUE / sr; ft -= std::floor(ft); const float semis = bend + mod[TONO] * 12 + seno(fv) * mod[VIBRATO] * .8f, ten = hil ? gs[TENSION] : 0, ene = hil ? gs[ENERGIA] : 0;
    const Mando mv{mod[BRILLO], .35f, .25f, mod[CAIDA], mod[DESAFINE], mod[SOSTEN], 0}; Mando mh = mv; mh.energia = hil ? ene : .4f; mh.tension = hil ? ten : .3f; float x[BLOQUE]{}, y[BLOQUE]{};
    const float mulV = std::exp2(semis / 12), mulH = std::exp2((semis + ten * estira) / 12);
    for (int i = 0; i < 5; ++i) { const float o = gesto[HILO1 + i]; const bool q = hil ? (est[i] ? o > .35f : o > .6f) : acorde > 0; auto& c = cu[i]; notaVista[i].store(notaHilo(i), std::memory_order_relaxed); if (q) c.hzDest = hzDe(notaHilo(i)); if (q && (!est[i] || (cambia && !hil))) { ponCapas(c); c.abre(hzDe(notaHilo(i)), .8f); } if (!q && est[i]) c.cierra(); est[i] = q; ponCapas(c); c.corre(x, y, BLOQUE, mulH, mezcla[0], mezcla[1], at, re, mh, .42f); nivelHilo[i].store(c.viva ? c.g : 0.f, std::memory_order_relaxed); }
    for (auto& v : vz) { ponCapas(v); v.corre(x, y, BLOQUE, mulV, mezcla[0], mezcla[1], at, re, mv, .42f); }
    if (mod[TREMOLO] > .001f) { const float g = 1 - mod[TREMOLO] * (.5f + .5f * seno(ft)); trem += .3f * (g - trem); } else trem += .3f * (1 - trem); for (int i = 0; i < BLOQUE; ++i) { x[i] *= trem; y[i] *= trem; }
    tb[0].corre(x, y, BLOQUE); tb[1].corre(x, y, BLOQUE); fx.corre(x, y, BLOQUE, mod, tiempoDelay); std::memcpy(bl, x, sizeof x); std::memcpy(br, y, sizeof y);
  }
  float sr = 48000, gs[N_GESTOS]{}, fv = 0, ft = 0, bend = 0, trem = 1, bl[BLOQUE]{}, br[BLOQUE]{}; Voz cu[5], vz[8]; bool est[5]{}, sost[128]{}, ret[128]{}, ped = false, pega[2]{}; int af[5]{}, nAf = 0, acorde = 0, res = 0; uint32_t reloj = 0; Efectos fx; Tambor tb[2];
};
}
