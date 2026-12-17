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
  else if (unidad == "paso") { int s = (int)std::ceil(r - .001f) - 1; if (s < 0) return "Silencio"; std::snprintf(b, 64, "%d semitonos", s); }
  else if (unidad == "x" || unidad == "bpm") std::snprintf(b, 64, unidad == "x" ? "x %.1f" : "%.0f bpm", r);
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
    int en = E(q + ".nota", n + " nota", 1), ea = E(q + ".ancho", n + " ancho", .5f), en2 = E(q + ".nota2", n + " nota 2", .25f), en3 = E(q + ".nota3", n + " nota 3", .25f);
    for (int j = 0; j < 3; ++j) {
      int k = g * 3 + j + 1; std::string o = "osc" + std::to_string(k), m = "Oscilador " + std::to_string(k);
      int op = P(o + ".tono", m + " tono", 0, -12, 12, Esc::Lin, "semitonos"); P(o + ".fino", m + " fino", 0, -1, 1, Esc::Lin, "semitonos"); P(o + ".pie", m + " octava", 2, 0, 0, Esc::Op, "", {"32'", "16'", "8'", "4'", "2'"});
      int em = E(o + ".mod", m + " modulación", .2f); int s0 = S(o + ".sierra", m + " sierra"); S(o + ".tri", m + " triángulo"); S(o + ".cuad", m + " cuadrada"); S(o + ".seno", m + " seno");
      if (j) P(o + ".sync", m + " sincronía con el " + std::to_string(g * 3 + 1), 0, 0, 0, Esc::Op, "", {"Libre", "Suave", "Dura"});
      R.nodos.push_back({Tipo::Osc, k - 1, op, gp, {em, en, ea, en2, en3}, s0, 4});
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
    P(q + ".tempo", n + " con el tempo", 0, 0, 0, Esc::Op, "", {"Libre", "4 compases", "2 compases", "1 compás", "1/2", "1/4", "1/8", "1/8 T", "1/16", "1/32"});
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
    int a = E(q + ".ent", n + " audio", 1), m = E(q + ".mod", n + " modulación", 1), m2 = E(q + ".mod2", n + " modulación 2", .25f), m3 = E(q + ".mod3", n + " modulación 3", .25f); R.nodos.push_back({Tipo::Filtro, i, b, -1, {a, m, m2, m3}, S(q, n), 1});
  }
  for (int i = 0; i < 2; ++i) {
    std::string k = std::to_string(i + 1), q = "salida" + k, n = "Salida " + k; int b = P(q + ".vol", n + " volumen", .316f, 0, 1, Esc::Lin, "%"); adsr(q, n, .004f, .5f, .8f, .25f); P(q + ".pan", n + " paneo", 0, -1, 1, Esc::Lin, "%"); P(q + ".tt", n + " tramo extra, tiempo", .001f, .001f, 5, Esc::Exp, "s"); P(q + ".tn", n + " tramo extra, nivel", .7f, 0, 1, Esc::Lin, "%");
    int a = E(q + ".ent", n + " audio", 1), m = E(q + ".mod", n + " modulación", 1); R.nodos.push_back({Tipo::Salida, i, b, -1, {a, m}, (int)R.sals.size(), 0});
  }
  { int b = P("vocal.boca", "Vocal boca", .1f, 0, 1, Esc::Lin, "%"); P("vocal.fuerza", "Vocal fuerza", .8f, 0, 1, Esc::Lin, "%"); int a = E("vocal.ent", "Vocal audio", 1), m = E("vocal.mod", "Vocal modulación", .5f); R.nodos.push_back({Tipo::Vocal, 0, b, -1, {a, m}, S("vocal", "Vocal"), 1}); }
  { int b = P("anillo.mezcla", "Anillo mezcla", 1, 0, 1, Esc::Lin, "%"); P("anillo.nivel", "Anillo nivel", .8f, 0, 1, Esc::Lin, "%"); int a = E("anillo.ent1", "Anillo entrada 1", 1), c = E("anillo.ent2", "Anillo entrada 2", 1); R.nodos.push_back({Tipo::Anillo, 0, b, -1, {a, c}, S("anillo", "Anillo"), 1}); }
  { int b = P("corre.hz", "Corre hertz", 20, .05f, 4000, Esc::Exp, "Hz"); P("corre.mezcla", "Corre mezcla", 1, 0, 1, Esc::Lin, "%"); int a = E("corre.ent", "Corre audio", 1), m = E("corre.mod", "Corre modulación", .3f); int s0 = S("corre.sube", "Corre sube"); S("corre.baja", "Corre baja"); R.nodos.push_back({Tipo::Corre, 0, b, -1, {a, m}, s0, 2}); }
  for (int i = 0; i < 4; ++i) { std::string k = std::to_string(i + 1), q = "seguidor" + k, n = "Seguidor " + k; int b = P(q + ".sens", n + " sensibilidad", 2, .25f, 16, Esc::Exp, "x"); P(q + ".suave", n + " suavidad", .05f, .002f, 2, Esc::Exp, "s"); int a = E(q + ".ent", n + " audio", 1); int s0 = S(q, n); S(q + ".disp", n + " disparo"); R.nodos.push_back({Tipo::Seg, i, b, -1, {a}, s0, 2}); }
  { int b = P("retardo.t1", "Retardo tiempo 1", .1f, .001f, 4, Esc::Exp, "s"); P("retardo.t2", "Retardo tiempo 2", .25f, .001f, 4, Esc::Exp, "s"); P("retardo.modo", "Retardo modo", 0, 0, 0, Esc::Op, "", {"Separados", "Paralelo", "En fila"}); int a = E("retardo.ent1", "Retardo entrada 1", 1), c = E("retardo.ent2", "Retardo entrada 2", 1); int s0 = S("retardo1", "Retardo 1"); S("retardo2", "Retardo 2"); R.nodos.push_back({Tipo::Ret, 0, b, -1, {a, c}, s0, 2}); }
  { int s0 = (int)R.sals.size(); for (int l = 1; l <= 4; ++l) { std::string k = std::to_string(l); S("linea" + k + ".nota", "Línea " + k + " nota"); S("linea" + k + ".golpe", "Línea " + k + " golpe"); }
    P("sec.andar", "Secuencia", 0, 0, 0, Esc::Op, "", {"Parada", "Andando"}); P("sec.paso", "Secuencia tamaño del paso", 3, 0, 0, Esc::Op, "", {"1/4", "1/8", "1/8 T", "1/16", "1/16 T", "1/32"}); P("sec.tempo", "Secuencia tempo propio", 120, 40, 240, Esc::Lin, "bpm"); P("sec.swing", "Secuencia swing", 0, 0, .6f, Esc::Lin, "%"); P("sec.golpe", "Secuencia largo del golpe", .5f, .05f, .95f, Esc::Lin, "%");
    for (int l = 1; l <= 4; ++l) { std::string q = "linea" + std::to_string(l), n = "Línea " + std::to_string(l); P(q + ".largo", n + " largo", 2, 0, 0, Esc::Op, "", {"8 pasos", "12 pasos", "16 pasos", "24 pasos"}); P(q + ".rumbo", n + " rumbo", 0, 0, 0, Esc::Op, "", {"Adelante", "Atrás", "Ida y vuelta", "Al azar"}); P(q + ".suave", n + " suavidad", .001f, .001f, 1, Esc::Exp, "s"); for (int i = 1; i <= 24; ++i) { int x = P(q + ".p" + std::to_string(i), n + " paso " + std::to_string(i), 0, 0, 25, Esc::Lin, "paso"); R.params[(size_t)x].autom = false; } }
    R.nodos.push_back({Tipo::Sec, 0, R.p("sec.andar"), -1, {}, s0, 8}); }
  auto vcas = [&](std::string q, std::string n) { P(q + ".en1", n + " en salida 1", 1, 0, 0, Esc::Op, "", {"No", "Sí"}); P(q + ".en2", n + " en salida 2", 1, 0, 0, Esc::Op, "", {"No", "Sí"}); };
  const char* fb[14] = {"80", "125", "175", "250", "350", "500", "700", "1k", "1.4k", "2k", "2.8k", "4k", "5.6k", "12k"};
  for (int i = 0; i < 14; ++i) P("banda" + std::to_string(i + 1), std::string("Banda ") + fb[i], 0, -15, 15, Esc::Lin, "dB");
  P("banco.ancho", "Banco resonancia", .4f, 0, 1, Esc::Lin, "%"); P("banco.nivel", "Banco nivel", 0, -15, 15, Esc::Lin, "dB"); vcas("banco", "Banco");
  P("efecto.tipo", "Efecto tipo", 0, 0, 0, Esc::Op, "", {"Coro", "Fase"}); P("efecto.vel", "Efecto velocidad", .6f, .02f, 12, Esc::Exp, "Hz"); P("efecto.fondo", "Efecto fondo", .5f, 0, 1, Esc::Lin, "%"); P("efecto.anchura", "Efecto anchura", .8f, 0, 1, Esc::Lin, "%"); P("efecto.mezcla", "Efecto mezcla", 0, 0, 1, Esc::Lin, "%"); P("efecto.coro", "Efecto clase de coro", 1, 0, 0, Esc::Op, "", {"Simple", "Medio", "Complejo"}); P("efecto.etapas", "Efecto etapas de fase", 0, 0, 0, Esc::Op, "", {"6", "12"}); P("efecto.res", "Efecto resonancia", .4f, 0, .95f, Esc::Lin, "%"); vcas("efecto", "Efecto");
  P("eco.izq", "Eco tiempo izquierdo", .375f, .02f, 2, Esc::Exp, "s"); P("eco.der", "Eco tiempo derecho", .5f, .02f, 2, Esc::Exp, "s"); P("eco.rep", "Eco repeticiones", .45f, 0, 1, Esc::Lin, "%"); P("eco.mezcla", "Eco mezcla", 0, 0, 1, Esc::Lin, "%"); P("eco.cruce", "Eco cruce", .3f, 0, 1, Esc::Lin, "%"); P("eco.tono", "Eco brillo", 5000, 400, 16000, Esc::Exp, "Hz"); P("eco.tempo", "Eco con el tempo", 0, 0, 0, Esc::Op, "", {"Libre", "Con el tempo"}); vcas("eco", "Eco");
  std::vector<std::string> dest = {"Corte del filtro 1", "Corte del filtro 2", "Corte del filtro 3", "Resonancia 1", "Resonancia 2", "Modulación 1", "Modulación 2", "Boca", "Corre hertz", "Velocidad LFO 1", "Ancho 1 a 3", "Eco"};
  for (int i = 0; i < 2; ++i) { int x = P(i ? "mariposa.y" : "mariposa.x", i ? "Mariposa arriba y abajo" : "Mariposa a los lados", i ? 5.f : 0.f, 0, 0, Esc::Op, "", dest); R.params[(size_t)x].autom = false; }
  { std::vector<std::string> ve, ir = {"Sigue normal"}; for (int i = 1; i <= 8; ++i) ve.push_back(i == 1 ? "1 vez" : std::to_string(i) + " veces"); for (int i = 1; i <= 24; ++i) ir.push_back("Salta al " + std::to_string(i));
    for (int l = 1; l <= 4; ++l) for (int i = 1; i <= 24; ++i) { std::string q = "linea" + std::to_string(l), k = std::to_string(i), n = "Línea " + std::to_string(l) + " paso " + k; int x = P(q + ".v" + k, n + " se repite", 0, 0, 0, Esc::Op, "", ve); R.params[(size_t)x].autom = false; x = P(q + ".s" + k, n + " después", 0, 0, 0, Esc::Op, "", ir); R.params[(size_t)x].autom = false; } }
  { int s0 = S("tecla.nota", "Teclado nota"); S("tecla.fuerza", "Teclado fuerza"); S("tecla.golpe", "Teclado golpe"); S("tecla.rueda", "Teclado rueda"); S("tecla.presion", "Teclado presión"); S("externo", "Audio externo"); R.nodos.push_back({Tipo::Tecla, 0, 0, -1, {}, s0, 6}); }
  P("voces", "Voces a la vez", 1, 0, 0, Esc::Op, "", {"8", "16", "32"}); P("glis", "Deslizar por", 0, 0, 0, Esc::Op, "", {"Continuo", "Semitonos"});
  P("vibrato", "Vibrato", 0, 0, 1, Esc::Lin, "%");
  P("volumen", "Volumen general", .7f, 0, 1, Esc::Lin, "%"); P("modo", "Voces", 2, 0, 0, Esc::Op, "", {"Una voz", "Unísono", "Acordes"}); P("deslizar", "Deslizar", .001f, .001f, 3, Esc::Exp, "s"); P("rueda", "Rueda de tono", 2, 0, 24, Esc::Lin, "semitonos"); P("dinamica", "Fuerza al tocar", .6f, 0, 1, Esc::Lin, "%"); P("abre", "Unísono separación", .25f, 0, 1, Esc::Lin, "%"); P("deriva", "Deriva analógica", .3f, 0, 1, Esc::Lin, "%");
  R.duenio.resize(R.sals.size());
  for (size_t i = 0; i < R.nodos.size(); ++i) for (int s = 0; s < R.nodos[i].nSal; ++s) R.duenio[(size_t)(R.nodos[i].sal + s)] = (int)i;
  return R;
}
const Registro& reg() { static const Registro R = arma(); return R; }
Parche vacio() { Parche p; for (auto& x : reg().params) p.v.push_back(x.def); return p; }
}
