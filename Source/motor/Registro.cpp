#include "Registro.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
namespace ale {
static float lim(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
float Param::real(float v) const {
  v = lim(v, 0, 1);
  if (esc == Esc::Exp) return min * std::pow(max / min, v);
  if (esc == Esc::Op) return std::round(v * (float)(ops.size() - 1));
  return min + (max - min) * v;
}
float Param::norm(float r) const {
  if (esc == Esc::Exp) return lim(std::log(r / min) / std::log(max / min), 0, 1);
  if (esc == Esc::Op) return lim(r / (float)(ops.size() - 1), 0, 1);
  return lim((r - min) / (max - min), 0, 1);
}
std::string Param::texto(float v) const {
  float r = real(v); char b[64];
  if (esc == Esc::Op) return ops[(size_t)r];
  if (unidad == "Hz") { if (r >= 1000) std::snprintf(b, 64, "%.2f kHz", r / 1000); else std::snprintf(b, 64, r < 20 ? "%.2f Hz" : "%.0f Hz", r); }
  else if (unidad == "s") { if (r < 1) std::snprintf(b, 64, "%.0f ms", r * 1000); else std::snprintf(b, 64, "%.2f s", r); }
  else if (unidad == "%") std::snprintf(b, 64, "%.0f %%", r * 100);
  else std::snprintf(b, 64, "%+.2f %s", r, unidad.c_str());
  return b;
}
static int busca(const std::unordered_map<std::string, int>& m, const std::string& k) { auto i = m.find(k); return i == m.end() ? -1 : i->second; }
int Registro::p(const std::string& k) const { return busca(ip, k); }
int Registro::e(const std::string& k) const { return busca(ie, k); }
int Registro::s(const std::string& k) const { return busca(is, k); }

static Registro arma() {
  Registro R;
  auto P = [&](std::string id, std::string nom, float def, float a, float b, Esc e, std::string u, std::vector<std::string> ops = {}) {
    Param x{id, nom, 0, a, b, e, u, ops}; x.def = x.norm(def); R.ip[id] = (int)R.params.size(); R.params.push_back(x); return (int)R.params.size() - 1; };
  auto E = [&](std::string id, std::string nom, float c) { R.ie[id] = (int)R.ents.size(); R.ents.push_back({id, nom, c}); return (int)R.ents.size() - 1; };
  auto S = [&](std::string id, std::string nom) { R.is[id] = (int)R.sals.size(); R.sals.push_back({id, nom}); return (int)R.sals.size() - 1; };
  auto adsr = [&](std::string id, std::string n, float a, float d, float s, float r) {
    int b = P(id + ".a", n + " ataque", a, .001f, 10, Esc::Exp, "s"); P(id + ".d", n + " caída", d, .002f, 15, Esc::Exp, "s"); P(id + ".s", n + " sostén", s, 0, 1, Esc::Lin, "%"); P(id + ".r", n + " final", r, .002f, 15, Esc::Exp, "s"); return b; };
  for (int g = 0; g < 3; ++g) {
    std::string G = std::to_string(g + 1), q = "grupo" + G, n = "Osciladores " + std::to_string(g * 3 + 1) + " a " + std::to_string(g * 3 + 3);
    int gp = P(q + ".afinar", n + " afinar", 0, -12, 12, Esc::Lin, "semitonos"); P(q + ".ancho", n + " ancho", .5f, .03f, .97f, Esc::Lin, "%");
    P(q + ".sigue", n + " sigue", 0, 0, 0, Esc::Op, "", {"El teclado", "Nota fija", "Lento"});
    int en = E(q + ".nota", n + " nota", 1), ea = E(q + ".ancho", n + " ancho", .5f);
    for (int j = 0; j < 3; ++j) {
      int k = g * 3 + j + 1; std::string o = "osc" + std::to_string(k), m = "Oscilador " + std::to_string(k);
      int op = P(o + ".tono", m + " tono", 0, -12, 12, Esc::Lin, "semitonos"); P(o + ".fino", m + " fino", 0, -1, 1, Esc::Lin, "semitonos"); P(o + ".pie", m + " octava", 2, 0, 0, Esc::Op, "", {"32'", "16'", "8'", "4'", "2'"});
      int em = E(o + ".mod", m + " modulación", .2f); int s0 = S(o + ".sierra", m + " sierra"); S(o + ".tri", m + " triángulo"); S(o + ".cuad", m + " cuadrada"); S(o + ".seno", m + " seno");
      R.nodos.push_back({Tipo::Osc, k - 1, op, gp, {em, en, ea}, s0, 4});
    }
  }
  for (int m = 0; m < 4; ++m) {
    std::vector<int> es; int b = -1;
    for (int c = 0; c < 4; ++c) { std::string k = std::to_string(m * 4 + c + 1), q = "canal" + k; int i = P(q + ".nivel", "Canal " + k, .7f, 0, 1, Esc::Lin, "%"); if (c == 0) b = i; es.push_back(E(q + ".ent", "Canal " + k, 1)); es.push_back(E(q + ".mod", "Canal " + k + " modulación", 1)); }
    std::string L(1, (char)('A' + m)); R.nodos.push_back({Tipo::Mez, m, b, -1, es, S("suma" + L, "Suma " + L), 1});
  }
  for (int i = 0; i < 6; ++i) { std::string k = std::to_string(i + 1), q = "env" + k, n = "Envolvente " + k; int b = adsr(q, n, .005f, .4f, .5f, .3f); R.nodos.push_back({Tipo::Env, i, b, -1, {E(q + ".disp", n + " disparo", 1)}, S(q, n), 1}); }
  for (int i = 0; i < 2; ++i) {
    std::string k = std::to_string(i + 1), q = "lfo" + k, n = "LFO " + k; int b = P(q + ".vel", n + " velocidad", i ? 5.f : .5f, .02f, 40, Esc::Exp, "Hz"); P(q + ".ret", n + " retardo", .001f, .001f, 5, Esc::Exp, "s"); P(q + ".forma", n + " forma", .5f, .03f, .97f, Esc::Lin, "%");
    int s0 = S(q + ".sierra", n + " sierra"); S(q + ".tri", n + " triángulo"); S(q + ".cuad", n + " cuadrada"); S(q + ".seno", n + " seno"); R.nodos.push_back({Tipo::Lfo, i, b, -1, {}, s0, 4});
  }
  { int b = P("ruido.color", "Ruido color", 0, 0, 1, Esc::Lin, "%"); P("ruido.graves", "Ruido graves", 800, 30, 16000, Esc::Exp, "Hz"); P("ruido.agudos", "Ruido agudos", 2000, 30, 16000, Esc::Exp, "Hz");
    int s0 = S("ruido.blanco", "Ruido blanco"); S("ruido.rosa", "Ruido rosa"); S("ruido.bajos", "Ruido bajos"); S("ruido.altos", "Ruido altos"); R.nodos.push_back({Tipo::Ruido, 0, b, -1, {}, s0, 4}); }
  { int b = P("azar.vel", "Azar velocidad", 6, .1f, 40, Esc::Exp, "Hz"); P("azar.suave1", "Azar suave 1", .001f, .001f, 2, Esc::Exp, "s"); P("azar.suave2", "Azar suave 2", .2f, .001f, 2, Esc::Exp, "s");
    int a = E("azar.ent1", "Azar entrada 1", 1), c = E("azar.ent2", "Azar entrada 2", 1); int s0 = S("azar.sale1", "Azar 1"); S("azar.sale2", "Azar 2"); R.nodos.push_back({Tipo::Azar, 0, b, -1, {a, c}, s0, 2}); }
  for (int i = 0; i < 3; ++i) {
    std::string k = std::to_string(i + 1), q = "filtro" + k, n = "Filtro " + k;
    int b = P(q + ".corte", n + " corte", 1200, 20, 18000, Esc::Exp, "Hz"); P(q + ".res", n + " resonancia", .15f, 0, 1, Esc::Lin, "%"); P(q + ".cant", n + " modulación", 0, -1, 1, Esc::Lin, "%"); P(q + ".tipo", n + " tipo", 0, 0, 0, Esc::Op, "", {"Graves 24", "Agudos 24", "Banda 24", "Multi 12"});
    P(q + ".sigue", n + " sigue al teclado", .3f, 0, 1, Esc::Lin, "%"); P(q + ".sat", n + " saturación", .25f, 0, 1, Esc::Lin, "%"); P(q + ".multi", n + " multi", 0, 0, 0, Esc::Op, "", {"Graves", "Banda", "Muesca", "Agudos"});
    int a = E(q + ".ent", n + " audio", 1), m = E(q + ".mod", n + " modulación", 1); R.nodos.push_back({Tipo::Filtro, i, b, -1, {a, m}, S(q, n), 1});
  }
  for (int i = 0; i < 2; ++i) {
    std::string k = std::to_string(i + 1), q = "salida" + k, n = "Salida " + k; int b = P(q + ".vol", n + " volumen", .5f, 0, 1, Esc::Lin, "%"); adsr(q, n, .004f, .5f, .8f, .25f); P(q + ".pan", n + " paneo", 0, -1, 1, Esc::Lin, "%");
    int a = E(q + ".ent", n + " audio", 1), m = E(q + ".mod", n + " modulación", 1); R.nodos.push_back({Tipo::Salida, i, b, -1, {a, m}, (int)R.sals.size(), 0});
  }
  { int b = P("vocal.boca", "Vocal boca", .1f, 0, 1, Esc::Lin, "%"); P("vocal.fuerza", "Vocal fuerza", .8f, 0, 1, Esc::Lin, "%"); int a = E("vocal.ent", "Vocal audio", 1), m = E("vocal.mod", "Vocal modulación", .5f); R.nodos.push_back({Tipo::Vocal, 0, b, -1, {a, m}, S("vocal", "Vocal"), 1}); }
  { int b = P("anillo.mezcla", "Anillo mezcla", 1, 0, 1, Esc::Lin, "%"); P("anillo.nivel", "Anillo nivel", .8f, 0, 1, Esc::Lin, "%"); int a = E("anillo.ent1", "Anillo entrada 1", 1), c = E("anillo.ent2", "Anillo entrada 2", 1); R.nodos.push_back({Tipo::Anillo, 0, b, -1, {a, c}, S("anillo", "Anillo"), 1}); }
  { int b = P("corre.hz", "Corre hertz", 20, .05f, 4000, Esc::Exp, "Hz"); P("corre.mezcla", "Corre mezcla", 1, 0, 1, Esc::Lin, "%"); int a = E("corre.ent", "Corre audio", 1), m = E("corre.mod", "Corre modulación", .3f); int s0 = S("corre.sube", "Corre sube"); S("corre.baja", "Corre baja"); R.nodos.push_back({Tipo::Corre, 0, b, -1, {a, m}, s0, 2}); }
  P("volumen", "Volumen general", .7f, 0, 1, Esc::Lin, "%"); P("modo", "Voces", 2, 0, 0, Esc::Op, "", {"Una voz", "Unísono", "Acordes"}); P("deslizar", "Deslizar", .001f, .001f, 3, Esc::Exp, "s"); P("rueda", "Rueda de tono", 2, 0, 24, Esc::Lin, "semitonos"); P("dinamica", "Fuerza al tocar", .6f, 0, 1, Esc::Lin, "%"); P("abre", "Unísono separación", .25f, 0, 1, Esc::Lin, "%"); P("deriva", "Deriva analógica", .3f, 0, 1, Esc::Lin, "%");
  R.duenio.resize(R.sals.size());
  for (size_t i = 0; i < R.nodos.size(); ++i) for (int s = 0; s < R.nodos[i].nSal; ++s) R.duenio[(size_t)(R.nodos[i].sal + s)] = (int)i;
  return R;
}
const Registro& reg() { static const Registro R = arma(); return R; }
Parche vacio() { Parche p; for (auto& x : reg().params) p.v.push_back(x.def); return p; }
}
