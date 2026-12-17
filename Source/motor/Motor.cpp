#include "Motor.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
namespace ale {
static constexpr float PI = 3.14159265f;
static inline float lim(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
static inline float p2(float x) { x = lim(x, -24, 20); int i = (int)(x + 64.f) - 64; float f = x - (float)i; float r = 1 + f * (.6931472f + f * (.2402265f + f * (.0555036f + f * (.0096181f + f * .0013334f)))); uint32_t b = (uint32_t)(i + 127) << 23; float e; std::memcpy(&e, &b, 4); return r * e; }
static inline float seno(float p) { p -= .5f; float x = p * 2; float y = 4 * x * (1 - std::fabs(x)); y = .225f * (y * std::fabs(y) - y) + y; return -y; }   // p de 0 a 1
static inline float senoF(float p) { p -= std::floor(p); float x = p < .25f ? p : p < .75f ? .5f - p : p - 1; x *= 2 * PI; float q = x * x; return x * (1 + q * (-.16666667f + q * (.00833333f + q * (-.00019841f + q * .0000027557f)))); }
static inline float th(float x) { x = lim(x, -3, 3); float q = x * x; return x * (27 + q) / (27 + 9 * q); }
static inline float tang(float x) { x *= PI; float q = x * x; return x * (945 - 105 * q + q * q) / (945 - 420 * q + 15 * q * q); }
static inline float azar(uint32_t& s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(int32_t)s * (1.f / 2147483648.f); }
// Escalon suavizado (B-spline cubico). t = distancia en muestras al salto
static inline float blep(float t) {
  if (t <= -2 || t >= 2) return 0;
  if (t < -1) { float u = t + 2; u *= u; return u * u * (1.f / 24); }
  if (t < 0) { float u = t + 1; return 1.f / 24 + u * (1.f / 6 + u * (.25f + u * (1.f / 6 - u * .125f))); }
  if (t < 1) { float q = t * t; return -.5f + t * (2.f / 3) - q * t * (1.f / 3) + q * q * .125f; }
  float u = t - 1; return -1.f / 24 + u * (1.f / 6 + u * (-.25f + u * (1.f / 6 - u * (1.f / 24))));
}
static inline float salto(float p, float dt, float idt) { float r = 0; if (p < 2 * dt) r += blep(p * idt); if (p > 1 - 2 * dt) r += blep((p - 1) * idt); return r; }
static inline float esquina(float p, float dt, float idt) { float t = p < .5f ? p : p - 1; t = std::fabs(t * idt); if (t >= 1) return 0; (void)dt; t = 1 - t; return t * t * t * (1.f / 6); }

std::unique_ptr<Plan> planea(const std::vector<Cable>& cs) {
  auto& R = reg(); auto P = std::make_unique<Plan>(); P->src.fill(-1); int nn = (int)R.nodos.size();
  for (auto& c : cs) if (c.s >= 0 && c.e >= 0 && c.s < (int)R.sals.size() && c.e < (int)R.ents.size()) P->src[(size_t)c.e] = c.s;
  for (auto& n : R.nodos) if (n.tipo == Tipo::Salida) P->sal[n.num] = P->src[(size_t)n.ent[0]] >= 0;
  // Tarjan siguiendo "de quien dependo": entrega primero las fuentes y junta las retroalimentaciones
  std::vector<int> idx((size_t)nn, -1), low((size_t)nn), pila; std::vector<bool> en((size_t)nn, false); int c = 0; std::vector<int> pos((size_t)nn, -1), grupo((size_t)nn, -1);
  std::function<void(int)> ve = [&](int v) {
    size_t V = (size_t)v; idx[V] = low[V] = c++; pila.push_back(v); en[V] = true; bool yo = false; std::vector<int> post;
    for (int e : R.nodos[V].ent) { int s = P->src[(size_t)e]; if (s < 0) continue; P->usada[(size_t)s] = true; int w = R.duenio[(size_t)s]; if (w == v) yo = true; if (idx[(size_t)w] < 0) { ve(w); low[V] = std::min(low[V], low[(size_t)w]); } else if (en[(size_t)w]) low[V] = std::min(low[V], idx[(size_t)w]); }
    if (low[V] == idx[V]) { Plan::Tramo t{(int)P->orden.size(), 0, false}; int w; std::vector<int> g; do { w = pila.back(); pila.pop_back(); en[(size_t)w] = false; g.push_back(w); } while (w != v);
      for (int x : g) { pos[(size_t)x] = (int)P->orden.size(); grupo[(size_t)x] = (int)P->tramos.size(); P->orden.push_back(x); } t.num = (int)g.size(); t.lazo = t.num > 1 || yo; P->tramos.push_back(t); }
  };
  for (int i = 0; i < nn; ++i) if (R.nodos[(size_t)i].tipo == Tipo::Salida && P->sal[R.nodos[(size_t)i].num] && idx[(size_t)i] < 0) ve(i);
  for (int i = 0; i < nn; ++i) if (pos[(size_t)i] >= 0) for (int e : R.nodos[(size_t)i].ent) { int s = P->src[(size_t)e]; if (s < 0) continue; size_t w = (size_t)R.duenio[(size_t)s]; if (grupo[w] == grupo[(size_t)i] && pos[w] >= pos[(size_t)i]) P->atras[(size_t)i][(size_t)e] = 1; }
  return P;
}

Motor::Motor() {
  auto& R = reg(); for (size_t i = 0; i < NP; ++i) v[i] = i < R.params.size() ? R.params[i].def : 0; for (size_t i = 0; i < NE; ++i) cant[i] = i < R.ents.size() ? R.ents[i].cant : 0;
  iVol = R.p("volumen"); pSec = R.p("sec.andar"); pBan = R.p("banda1"); pEfe = R.p("efecto.tipo"); pEco = R.p("eco.izq"); iVib = R.p("vibrato"); pV = R.p("linea1.v1"); iVoc = R.p("voces"); iGli = R.p("glis"); for (auto& x : pasoUI) x = -1; iModo = R.p("modo"); iDes = R.p("deslizar"); iRue = R.p("rueda"); iDin = R.p("dinamica"); iAbre = R.p("abre"); iDer = R.p("deriva");
  plan = planea({}); teclas.reserve(128); prepara(48000);
}
void Motor::prepara(double f) {
  fsH = f; os = (f > 80000 || sobre.load()) ? 1 : 2; fs = f * os; ifs = (float)(1 / fs); fi = fn = N / os;
  double sum = 0; const int M = 47; for (int i = 0; i < M; ++i) { double x = i - 23, a = x == 0 ? .5 : std::sin(3.14159265358979 * x * .5) / (3.14159265358979 * x); double w = .35875 - .48829 * std::cos(2 * 3.14159265358979 * (i + .5) / M) + .14128 * std::cos(4 * 3.14159265358979 * (i + .5) / M) - .01168 * std::cos(6 * 3.14159265358979 * (i + .5) / M); fir[i] = (float)(a * w); sum += fir[i]; }
  for (int i = 0; i < M; ++i) fir[i] /= (float)sum;
  auto& R = reg(); for (size_t i = 0; i < R.params.size(); ++i) { vs[i] = v[i]; r0[i] = r1[i] = R.params[i].real(vs[i]); } for (size_t i = 0; i < NE; ++i) c0[i] = c1[i] = cant[i];
  std::memset(cola, 0, sizeof cola); calla(); int lc = 1; while (lc < fsH * .06) lc *= 2; int le = 1; while (le < fsH * 2.1) le *= 2; for (auto& e : fx) { e = Efectos{}; e.cor.assign((size_t)lc * 2, 0); for (auto& q : e.eco) q.assign((size_t)le, 0); for (float& a : e.ant) a = 1e9f; } posS = 0;
}
void Motor::pon(std::unique_ptr<Plan> p) { std::lock_guard<std::mutex> l(llave); viejo.reset(); nuevo = std::move(p); hay = true; }
int Motor::vocesVivas() const { int c = 0; for (auto& z : vz) c += z.viva; return c; }
void Motor::calla() { uint32_t s = 7; for (auto& z : vz) { z = Voz{}; s = s * 1664525u + 1013904223u; z.semilla = s | 1; } teclas.clear(); std::memset(sostenidas, 0, sizeof sostenidas); ped = false; }
Voz& Motor::libre() {
  Voz* m = &vz[0]; float peor = 1e9f; int tope = 8 << (int)r1[iVoc];
  for (int i = 0; i < tope; ++i) { Voz& z = vz[(size_t)i]; if (!z.viva) return z; float p = (float)(z.edad - reloj + 0x40000000u) * 1e-9f + (z.gate ? 10.f : 0.f) + std::max(z.esal[0].y, z.esal[1].y); if (p < peor) { peor = p; m = &z; } }
  return *m;
}
void Motor::arranca(Voz& z, int n, float vel, bool liga) {
  bool nueva = !z.viva; z.nota = n; z.meta = (float)n; z.vel = vel; z.edad = ++reloj; z.gate = true; z.viva = true;
  if (nueva) { std::memset(z.buf, 0, sizeof z.buf); for (auto& e : z.env) e = {}; for (auto& e : z.esal) e = {}; for (int i = 0; i < 9; ++i) { z.oph[i] = azar(z.semilla) * .5f + .5f; } std::memset(z.esc, 0, sizeof z.esc); for (auto& f : z.svf) f[0] = f[1] = {}; for (auto& f : z.voc) f = {}; std::memset(z.hx, 0, sizeof z.hx); std::memset(z.hy, 0, sizeof z.hy); z.aph = 1; }
  if (!liga) { for (auto& e : z.env) { e.fase = 1; e.g = true; } for (auto& e : z.esal) { e.fase = 1; e.g = true; } z.lt[0] = z.lt[1] = 0; if (nueva) z.lph[0] = z.lph[1] = 0; }
}
static float ultima = 60;
void Motor::notaOn(int n, float vel) {
  int modo = (int)r1[iModo]; teclas.erase(std::remove(teclas.begin(), teclas.end(), n), teclas.end()); bool habia = !teclas.empty(); if (!habia && !anda) posS = 0; teclas.push_back(n); sostenidas[n] = false;
  bool des = r1[iDes] > .0015f;
  if (modo == 2) { for (auto& z : vz) if (z.viva && z.gate && z.nota == n) { arranca(z, n, vel, false); return; } Voz& z = libre(); arranca(z, n, vel, false); z.tono = des ? ultima : (float)n; z.pan = 0; z.desaf = 0; }
  else { int c = modo ? 5 : 1; for (int i = 0; i < VOCES; ++i) { Voz& z = vz[(size_t)i]; if (i >= c) { z.gate = false; continue; } bool viva = z.viva && z.gate; arranca(z, n, vel, habia && viva); if (!viva) z.tono = des ? ultima : (float)n; float x = c == 1 ? 0 : (float)i / (float)(c - 1) * 2 - 1; z.desaf = x; z.pan = x * .7f; } }
  ultima = (float)n;
}
void Motor::notaOff(int n) {
  if (ped) { sostenidas[n] = true; return; }
  teclas.erase(std::remove(teclas.begin(), teclas.end(), n), teclas.end()); int modo = (int)r1[iModo];
  if (modo == 2) { for (auto& z : vz) if (z.gate && z.nota == n) z.gate = false; }
  else if (teclas.empty()) { for (auto& z : vz) z.gate = false; }
  else for (auto& z : vz) if (z.viva && z.gate) { z.nota = teclas.back(); z.meta = (float)z.nota; ultima = z.meta; }
}
void Motor::pedal(bool b) { ped = b; if (!b) for (int i = 0; i < 128; ++i) if (sostenidas[i]) { sostenidas[i] = false; notaOff(i); } }

static inline float env(EnvS& e, bool g, float ka, float kd, float s, float kr, float kt = 0, float nt = 1) {   // kt, nt: tramo extra entre ataque y caida
  if (g != e.g) { e.fase = g ? 1 : 3; e.t = 0; } e.g = g;
  if (e.fase == 1) { e.y += (1.25f - e.y) * ka; if (e.y >= 1) { e.y = 1; e.fase = kt > 0 ? 4 : 2; } }
  else if (e.fase == 4) { e.y += (nt - 1) * kt; e.t += kt; if (e.t >= 1) { e.t = 0; e.fase = 2; } }
  else if (e.fase == 2) e.y += (s - e.y) * kd;
  else if (e.fase == 3) { e.y += (-.0005f - e.y) * kr; if (e.y <= 0) { e.y = 0; e.fase = 0; } }
  return e.y;
}
static inline void svf(Svf& s, float x, float g, float R2, float& lp, float& bp, float& hp) { hp = (x - (R2 + g) * s.a - s.b) / (1 + R2 * g + g * g); float v1 = g * hp; bp = v1 + s.a; s.a = v1 + bp; float v2 = g * bp; lp = v2 + s.b; s.b = v2 + lp; s.a = lim(s.a, -8, 8); s.b = lim(s.b, -8, 8); }

void Motor::nodo(Voz& z, int in_, int k0, int n) {
  const Nodo& q = reg().nodos[(size_t)in_]; at = plan->atras[(size_t)in_].data(); float* o0 = z.buf[q.sal < NS ? q.sal : 0]; int p = q.par, fin = k0 + n;
  switch (q.tipo) {
    case Tipo::Osc: {
      int i = q.num, g = q.par2; bool us = plan->usada[(size_t)q.sal], ut = plan->usada[(size_t)q.sal + 1], uc = plan->usada[(size_t)q.sal + 2], un = plan->usada[(size_t)q.sal + 3];
      if (k0 == 0) z.oder[i] += (azar(z.semilla) * .02f - z.oder[i]) * .0008f;
      int sig = (int)r1[g + 2]; float nota = sig == 1 ? 60.f : sig == 2 ? 60.f - 96 : z.toca;
      float base = (nota - 69 + r1[g] + r1[p] + r1[p + 1] + (r1[p + 2] - 2) * 12 + z.desaf * r1[iAbre] * .6f * (1 + .13f * (float)(i % 3)) + (z.oder[i] * 60 + (float)((i * 7 + (int)(&z - vz.data()) * 5) % 11 - 5) * .006f) * r1[iDer]) * (1.f / 12) + (sig == 2 ? 0 : bendS * r1[iRue] * (1.f / 12) + vibAct);
      base += 8.78135971f; // log2(440)
      bool fm2 = con(q.ent[3]) || con(q.ent[4]), fm = fm2 || con(q.ent[0]) || con(q.ent[1]), pw = con(q.ent[2]); float dt = lim(p2(base) * ifs, 0, .45f), idt = 1 / std::max(dt, 1e-9f), ph = z.oph[i];
      if (i % 3 && r1[p + 3] > .5f) { bool suave = r1[p + 3] < 1.5f;              // sincronia dura con esquinas suavizadas (dos muestras de espera)
        int m = p - (i % 3 == 2 ? 4 : 0) - 3; float bm = (nota - 69 + r1[g] + r1[m] + r1[m + 1] + (r1[m + 2] - 2) * 12) * (1.f / 12) + (sig == 2 ? 0 : bendS * r1[iRue] * (1.f / 12) + vibAct) + 8.78135971f; float dm = lim(p2(bm) * ifs, 1e-9f, .45f), mp = z.mph[i]; int w = z.pk4[i]; auto& B = z.pend[i];
        for (int k = k0; k < fin; ++k) {
          if (fm) { float gm = 4 * (in(z, q.ent[1], k) + in(z, q.ent[3], k) + in(z, q.ent[4], k)); dm = lim(p2(bm + gm) * ifs, 1e-9f, .45f); dt = lim(p2(base + gm + 4 * in(z, q.ent[0], k)) * ifs, 1e-9f, .45f); }
          float pwv = rp(g + 1, k); if (pw) pwv = lim(pwv + .5f * in(z, q.ent[2], k), .02f, .98f); for (int o = 0; o < 4; ++o) B[o][(w + 1) & 3] = 0;
          auto val = [&](int o, float a) { return o == 0 ? 2 * a - 1 : o == 1 ? (a < .5f ? 4 * a - 1 : 3 - 4 * a) : o == 2 ? (a < pwv ? 1.f : -1.f) : senoF(a); };
          auto suelta = [&](int o, float J, float d) { B[o][(w + 1) & 3] += J * blep(d + 1); B[o][w & 3] += J * blep(d); B[o][(w + 3) & 3] += J * blep(d - 1); B[o][(w + 2) & 3] += J * blep(d - 2); };
          auto avanza = [&](float from, float cuanto, float resta) { float a = from + cuanto; float v = dt; if (from < pwv && a >= pwv) suelta(2, -2, resta + (a - pwv) / v); if (a >= 1) { a -= 1; suelta(0, -2, resta + a / v); suelta(2, 2, resta + a / v); if (a >= pwv) suelta(2, -2, resta + (a - pwv) / v); } return a; };
          mp += dm; float nph;
          if (mp >= 1) { mp -= 1; float d = lim(mp / dm, 0, .9999f); float a = avanza(ph, dt * (1 - d), d); if (suave && a < .7f) nph = avanza(a, dt * d, 0); else { for (int o = 0; o < 4; ++o) suelta(o, val(o, 0) - val(o, a), d); nph = avanza(0, dt * d, 0); } } else nph = avanza(ph, dt, 0);
          ph = nph; for (int o = 0; o < 4; ++o) { B[o][w & 3] += val(o, ph); if (plan->usada[(size_t)(q.sal + o)]) o0[k + o * N] = B[o][(w + 2) & 3]; } ++w;
        }
        z.oph[i] = ph; z.mph[i] = mp; z.pk4[i] = w & 3; break; }
      float* bt = o0 + N; float* bc = o0 + 2 * N; float* bs = o0 + 3 * N;
      for (int k = k0; k < fin; ++k) {
        if (fm) { float q4 = in(z, q.ent[0], k) + in(z, q.ent[1], k); if (fm2) q4 += in(z, q.ent[3], k) + in(z, q.ent[4], k); dt = lim(p2(base + 4 * q4) * ifs, 1e-9f, .45f); idt = 1 / dt; }
        if (us) o0[k] = 2 * ph - 1 - 2 * salto(ph, dt, idt);
        if (ut) { float t = ph < .5f ? 4 * ph - 1 : 3 - 4 * ph; float pm = ph + .5f; if (pm >= 1) pm -= 1; bt[k] = t + 8 * dt * (esquina(ph, dt, idt) - esquina(pm, dt, idt)); }
        if (uc) { float w = rp(g + 1, k); if (pw) w = lim(w + .5f * in(z, q.ent[2], k), .02f, .98f); float b = ph - w; if (b < 0) b += 1; bc[k] = (ph < w ? 1.f : -1.f) + 2 * (salto(ph, dt, idt) - salto(b, dt, idt)); }
        if (un) bs[k] = senoF(ph);
        ph += dt; if (ph >= 1) ph -= 1;
      }
      z.oph[i] = ph; break; }
    case Tipo::Mez:
      for (int k = k0; k < fin; ++k) { float s = 0; for (int c = 0; c < 4; ++c) { int e = q.ent[(size_t)c * 2], m = q.ent[(size_t)c * 2 + 1]; if (!con(e)) continue; float a = rp(p + c, k); float x = in(z, e, k) * a * a * 1.2f; if (con(m)) x *= lim(in(z, m, k), -2, 2); s += x; } o0[k] = 2.5f * th(s * .4f); }
      break;
    case Tipo::Env: {
      float ka = 1 - std::exp(-ifs * 1.609f / r1[p]), kd = 1 - std::exp(-ifs * 4 / r1[p + 1]), kr = 1 - std::exp(-ifs * 5 / r1[p + 3]); bool ext = con(q.ent[0]);
      for (int k = k0; k < fin; ++k) o0[k] = env(z.env[q.num], ext ? in(z, q.ent[0], k) > .1f : z.gate, ka, kd, r1[p + 2], kr); break; }
    case Tipo::Lfo: {
      int i = q.num; float w = r1[p + 2], ret = r1[p + 1] > .0015f ? r1[p + 1] : 0; static const float DV[10] = {0, 16, 8, 4, 2, 1, .5f, 1.f / 3, .25f, .125f}; int dv = (int)r1[p + 3]; float hz = dv ? bpmUI.load(std::memory_order_relaxed) / 60 / DV[dv] : r1[p];
      for (int k = k0; k < fin; ++k) { float ph = z.lph[i], g = ret > 0 ? lim((z.lt[i] - ret) / (ret * .5f + .01f), 0, 1) : 1; z.lt[i] += ifs; o0[k] = (1 - 2 * ph) * g; o0[k + N] = (ph < w ? 2 * ph / w - 1 : 1 - 2 * (ph - w) / (1 - w)) * g; o0[k + 2 * N] = (ph < w ? 1.f : -1.f) * g; o0[k + 3 * N] = senoF(ph) * g; ph += hz * ifs; z.lph[i] = ph >= 1 ? ph - 1 : ph; } break; }
    case Tipo::Ruido: {
      float gl = 1 - std::exp(-2 * PI * r1[p + 1] * ifs), gh = 1 - std::exp(-2 * PI * r1[p + 2] * ifs);
      for (int k = k0; k < fin; ++k) { float w = azar(z.semilla); z.pk[0] = .99765f * z.pk[0] + w * .0990460f; z.pk[1] = .96300f * z.pk[1] + w * .2965164f; z.pk[2] = .57000f * z.pk[2] + w * 1.0526913f; float r = (z.pk[0] + z.pk[1] + z.pk[2] + w * .1848f) * .22f; float x = w + (r * 1.6f - w) * r1[p]; z.rlp += gl * (x - z.rlp); z.rhp += gh * (x - z.rhp); o0[k] = w; o0[k + N] = r; o0[k + 2 * N] = z.rlp; o0[k + 3 * N] = x - z.rhp; } break; }
    case Tipo::Azar: {
      float k1 = 1 - std::exp(-ifs * 4 / r1[p + 1]), k2 = 1 - std::exp(-ifs * 4 / r1[p + 2]);
      for (int k = k0; k < fin; ++k) { z.aph += r1[p] * ifs; if (z.aph >= 1) { z.aph -= std::floor(z.aph); z.av[0] = con(q.ent[0]) ? in(z, q.ent[0], k) : azar(z.semilla); z.av[1] = con(q.ent[1]) ? in(z, q.ent[1], k) : azar(z.semilla); } z.ay[0] += (z.av[0] - z.ay[0]) * k1; z.ay[1] += (z.av[1] - z.ay[1]) * k2; o0[k] = z.ay[0]; o0[k + N] = z.ay[1]; } break; }
    case Tipo::Filtro: {
      int i = q.num, tipo = (int)r1[p + 3], mu = (int)r1[p + 6]; float* s = z.esc[i]; float l0 = std::log2(r0[p]), l1 = std::log2(r1[p]), key = (z.toca - 60) * (1.f / 12) * r1[p + 4]; bool mod = con(q.ent[1]), m2 = con(q.ent[2]), m3 = con(q.ent[3]); float a0 = r0[p + 2], a1 = r1[p + 2]; a0 *= std::fabs(a0) * 9; a1 *= std::fabs(a1) * 9;
      float res = r1[p + 1], d = .5f * p2(r1[p + 5] * 3), id = 1 / d;
      for (int k = k0; k < fin; ++k) {
        float t = (float)k * (1.f / N), oc = l0 + (l1 - l0) * t + key; if (mod) oc += in(z, q.ent[1], k) * (a0 + (a1 - a0) * t); if (m2) oc += in(z, q.ent[2], k) * 9; if (m3) oc += in(z, q.ent[3], k) * 9;
        float g = tang(lim(p2(oc) * ifs, .00005f, .42f)), x = lim(in(z, q.ent[0], k), -4, 4), y;
        if (tipo == 0) {
          float K = res * 4.25f, b = 1 / (1 + g), G = g * b, G2 = G * G; float S = b * (G2 * G * s[0] + G2 * s[1] + G * s[2] + s[3]); x *= 1 + K * .35f; float e = (G2 * G2 * x + S) / (1 + K * G2 * G2); float u = th(d * (x - K * e)) * id;
          for (int j = 0; j < 4; ++j) { float v_ = (u - s[j]) * G; float yy = v_ + s[j]; s[j] = yy + v_; u = yy; } y = u;
        } else { float lp, bp, hp;
          if (tipo == 1) { svf(z.svf[i][0], th(x * d) * id, g, 1.848f, lp, bp, hp); svf(z.svf[i][1], hp, g, .765f * (1 - res) + .05f * res, lp, bp, hp); y = hp; }
          else if (tipo == 2) { float R2 = 1.6f * (1 - res) * (1 - res) + .06f; svf(z.svf[i][0], th(x * d) * id, g, R2, lp, bp, hp); svf(z.svf[i][1], bp * R2, g, R2, lp, bp, hp); y = bp * R2 * (1 + res); }
          else { float R2 = 1.9f * (1 - res) * (1 - res) + .03f; svf(z.svf[i][0], th(x * d) * id, g, R2, lp, bp, hp); y = mu == 0 ? lp : mu == 1 ? bp * std::min(1.f, R2 + .3f) : mu == 2 ? lp + hp : hp; }
        }
        o0[k] = lim(y, -4, 4);
      } break; }
    case Tipo::Salida: {
      int i = q.num; float ka = 1 - std::exp(-ifs * 1.609f / r1[p + 1]), kd = 1 - std::exp(-ifs * 4 / r1[p + 2]), kr = 1 - std::exp(-ifs * 5 / r1[p + 4]), kt = r1[p + 6] > .0015f ? ifs / r1[p + 6] : 0; bool am = con(q.ent[1]); float pa = lim(r1[p + 5] + z.pan, -1, 1), gl = std::sqrt(.5f * (1 - pa)), gr = std::sqrt(.5f * (1 + pa)), ve = 1 - r1[iDin] * (1 - z.vel * z.vel);
      for (int k = k0; k < fin; ++k) { float e = env(z.esal[i], z.gate, ka, kd, r1[p + 3], kr, kt, r1[p + 7]); float a = rp(p, k), x = in(z, q.ent[0], k) * e * a * a * 10 * ve; if (am) x *= lim(1 + in(z, q.ent[1], k), 0, 2); x = 2 * th(x * .5f); mez[i][0][k] += x * gl; mez[i][1][k] += x * gr; } break; }
    case Tipo::Vocal: {
      static const float F[5][3] = {{800, 1150, 2800}, {400, 1700, 2600}, {300, 2250, 3000}, {430, 820, 2600}, {325, 700, 2500}}; static const float A[3] = {1, .6f, .35f};
      if (k0 == 0) { float b = lim(r1[p] + in(z, q.ent[1], 0), 0, 1) * 3.999f; int j = (int)b; float f = b - (float)j; for (int c = 0; c < 3; ++c) z.vc[c][0] = tang(std::min(.4f, (F[j][c] + (F[j + 1][c] - F[j][c]) * f) * ifs)); }
      for (int k = k0; k < fin; ++k) { float x = lim(in(z, q.ent[0], k), -4, 4), y = 0; for (int c = 0; c < 3; ++c) { float lp, bp, hp; svf(z.voc[c], x, z.vc[c][0], .11f, lp, bp, hp); y += bp * .28f * A[c]; } o0[k] = lim(x + (y * 1.6f - x) * r1[p + 1], -4, 4); } break; }
    case Tipo::Anillo: { bool dos = con(q.ent[1]); float f = p2((z.toca - 69) / 12 + 8.78135971f + .5f) * ifs;
      for (int k = k0; k < fin; ++k) { float a = in(z, q.ent[0], k), b; if (dos) b = in(z, q.ent[1], k); else { z.anph += f; if (z.anph >= 1) z.anph -= 1; b = senoF(z.anph); } o0[k] = lim((a + (a * b * 1.3f - a) * rp(p, k)) * rp(p + 1, k), -4, 4); } break; }
    case Tipo::Sec: for (int s = 0; s < 8; ++s) std::memcpy(o0 + s * N + k0, sb[s] + k0, sizeof(float) * (size_t)n); break;
    case Tipo::Tecla: { float a = (z.toca - 60) * (1.f / 48), g = z.gate ? 1.f : 0.f; for (int k = k0; k < fin; ++k) { o0[k] = a; o0[k + N] = z.vel; o0[k + 2 * N] = g; o0[k + 3 * N] = vibS; o0[k + 4 * N] = presS; o0[k + 5 * N] = exB[k]; } break; }
    case Tipo::Seg: { int i = q.num; float ks = 1 - std::exp(-ifs * 3 / r1[p + 1]), ka = 1 - std::exp(-ifs * 3 / .003f); for (int k = k0; k < fin; ++k) { float x = std::fabs(in(z, q.ent[0], k)) * r1[p], &y = z.seg[i]; y += (x - y) * (x > y ? ka : ks); o0[k] = lim(y, 0, 1.5f); if (y > .5f) z.sg[i] = true; else if (y < .35f) z.sg[i] = false; o0[k + N] = z.sg[i] ? 1.f : 0.f; } break; }
    case Tipo::Ret: { int m = (int)r1[p + 2]; for (int k = k0; k < fin; ++k) { bool a = con(q.ent[0]) ? in(z, q.ent[0], k) > .1f : z.gate, b = con(q.ent[1]) ? in(z, q.ent[1], k) > .1f : z.gate; z.rt[0] = a ? z.rt[0] + ifs : 0; bool s1 = a && z.rt[0] >= r1[p]; if (m == 1) b = a; if (m == 2) b = s1; z.rt[1] = b ? z.rt[1] + ifs : 0; o0[k] = s1 ? 1.f : 0.f; o0[k + N] = b && z.rt[1] >= r1[p + 1] ? 1.f : 0.f; } break; }
    case Tipo::Corre: {
      static const float CO[2][4] = {{.47940087f, .87621849f, .97659759f, .99749926f}, {.16175850f, .73302893f, .94534970f, .99059915f}};
      for (int k = k0; k < fin; ++k) {
        float x = lim(in(z, q.ent[0], k), -4, 4), h[2]; for (int b = 0; b < 2; ++b) { float u = x; for (int j = 0; j < 4; ++j) { float y = CO[b][j] * (u + z.hy[b][j][1]) - z.hx[b][j][1]; z.hx[b][j][1] = z.hx[b][j][0]; z.hx[b][j][0] = u; z.hy[b][j][1] = z.hy[b][j][0]; z.hy[b][j][0] = y; u = y; } h[b] = u; } float I = z.hd; z.hd = h[0];
        float f = rp(p, k); if (con(q.ent[1])) f += in(z, q.ent[1], k) * 2000; z.cph += lim(f * ifs, -.4f, .4f); z.cph -= std::floor(z.cph); float c = senoF(z.cph + .25f), s = senoF(z.cph), m = r1[p + 1]; o0[k] = x + (I * c + h[1] * s - x) * m; o0[k + N] = x + (I * c - h[1] * s - x) * m;
      } break; }
  }
}
void Motor::voz(Voz& z) {
  float kd = r1[iDes] > .0015f ? 1 - std::exp(-(float)N * ifs * 5 / r1[iDes]) : 1; z.tono += (z.meta - z.tono) * kd; z.toca = r1[iGli] > .5f ? std::round(z.tono) : z.tono;
  for (auto& t : plan->tramos) {
    if (!t.lazo) nodo(z, plan->orden[(size_t)t.ini], 0, N);
    else for (int k = 0; k < N; ++k) for (int i = 0; i < t.num; ++i) nodo(z, plan->orden[(size_t)(t.ini + i)], k, 1);
  }
  bool suena = false; for (int i = 0; i < 2; ++i) if (plan->sal[i] && (z.esal[i].fase != 0)) suena = true; if (!suena && !z.gate) z.viva = false;
}
void Motor::bloque() {
  auto& R = reg();
  bool espera = hay.load(); if (espera && puerta <= 0) { std::unique_lock<std::mutex> l(llave, std::try_to_lock); if (l.owns_lock() && nuevo) { viejo = std::move(plan); plan = std::move(nuevo); hay = false; espera = false; for (auto& z : vz) std::memset(z.buf, 0, sizeof z.buf); } }
  float kp = 1 - std::exp(-(float)N * ifs / .004f);
  for (size_t i = 0; i < R.params.size(); ++i) { r0[i] = r1[i]; float m = v[i].load(std::memory_order_relaxed); if (vs[i] != m) { float d = m - vs[i]; vs[i] = (std::fabs(d) < 1e-5f || R.params[i].esc == Esc::Op) ? m : vs[i] + d * kp; r1[i] = R.params[i].real(vs[i]); } }
  for (size_t i = 0; i < R.ents.size(); ++i) { c0[i] = c1[i]; float m = cant[i].load(std::memory_order_relaxed); c1[i] += (m - c1[i]) * (std::fabs(m - c1[i]) < 1e-4f ? 1 : kp); dc[i] = (c1[i] - c0[i]) * (1.f / N); }
  bendS += (bend - bendS) * kp; vibS += (vib - vibS) * kp; presS += (pres - presS) * kp; { int h = N / os; for (int k = 0; k < h; ++k) { if (os == 1) exB[k] = exA[k]; else { exB[k * 2] = .5f * (exU + exA[k]); exB[k * 2 + 1] = exA[k]; exU = exA[k]; } } exi = 0; } vph += 5.6f * (float)N * ifs; vph -= std::floor(vph); vibAct = std::min(1.f, vib.load() + r1[iVib]) * senoF(vph) * (.6f / 12); secuencia();
  std::memset(mez, 0, sizeof mez);
  for (auto& z : vz) if (z.viva) { voz(z); bool mal = false; for (int k = 0; k < N; ++k) for (auto& b : mez) if (!(std::fabs(b[0][k]) < 1e4f) || !(std::fabs(b[1][k]) < 1e4f)) mal = true; if (mal) { uint32_t s = z.semilla | 1; z = Voz{}; z.semilla = s; std::memset(mez, 0, sizeof mez); } }
  float pu0 = puerta, meta = espera ? 0.f : 1.f, paso = (float)N * ifs / .003f; puerta = puerta < meta ? std::min(meta, puerta + paso) : std::max(meta, puerta - paso);
  int sal = 0;
  for (int k = 0; k < N; ++k) {
    float g = (pu0 + (puerta - pu0) * (float)(k + 1) * (1.f / N)); float x[4] = {mez[0][0][k] * g, mez[0][1][k] * g, mez[1][0][k] * g, mez[1][1][k] * g};
    if (os == 1) { for (int c = 0; c < 4; ++c) fifo[c][sal] = x[c]; ++sal; continue; }
    for (int c = 0; c < 4; ++c) cola[c][cp] = x[c]; cp = (cp + 1) & 63;
    if (k & 1) { for (int c = 0; c < 4; ++c) { float a = cola[c][(cp - 24) & 63] * fir[23]; for (int j = 0; j < 23; j += 2) a += fir[j] * (cola[c][(cp - 1 - j) & 63] + cola[c][(cp - 47 + j) & 63]); fifo[c][sal] = a; } ++sal; }
  }
  efectos(0, fifo[0], fifo[1], sal); efectos(1, fifo[2], fifo[3], sal); for (int k = 0; k < sal; ++k) { sfx[0][k] = fifo[0][k] + fifo[2][k]; sfx[1][k] = fifo[1][k] + fifo[3][k]; }
  fn = sal; fi = 0;
}
void Motor::corre(float* L, float* Rr, int n, const float* ext) {
  float m = 0;
  for (int i = 0; i < n; ++i) { if (fi >= fn) bloque(); if (exi < N) exA[exi++] = ext ? ext[i] : 0.f; float g = r1[iVol] * r1[iVol] * .9f; float a = sfx[0][fi] * g, b = sfx[1][fi] * g; ++fi; auto tope = [](float x) { float y = std::fabs(x); if (y < .7f) return x; y = .7f + .3f * th((y - .7f) / .3f); return x < 0 ? -y : y; }; L[i] = tope(a); Rr[i] = tope(b); m = std::max(m, std::max(std::fabs(L[i]), std::fabs(Rr[i]))); }
  pico.store(std::max(m, pico.load() * .9f));
}
}
