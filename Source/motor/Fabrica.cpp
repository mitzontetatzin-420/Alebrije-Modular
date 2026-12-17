// Sonidos de fabrica: cada uno es un parche completo con perillas y cables.
#include "Registro.h"
namespace ale {
namespace {
struct Arma {
  Parche p = vacio(); int col = 0;
  Arma(const char* n, const char* c) { p.nombre = n; p.clase = c; }
  Arma& r(const std::string& id, float real) { int i = reg().p(id); if (i >= 0) p.v[(size_t)i] = reg().params[(size_t)i].norm(real); else p.nombre = "FALTA " + id; return *this; }
  Arma& c(const std::string& s, const std::string& e, float cant = 99) { int a = reg().s(s), b = reg().e(e); if (a < 0 || b < 0) p.nombre = "FALTA " + s + " " + e; else p.cables.push_back({a, b, cant > 90 ? reg().ents[(size_t)b].cant : cant, col++ % 7}); return *this; }
  Arma& adsr(const std::string& q, float a, float d, float s, float f) { return r(q + ".a", a).r(q + ".d", d).r(q + ".s", s).r(q + ".r", f); }
  Arma& f(int i, int tipo, float corte, float res, float cant) { std::string q = "filtro" + std::to_string(i); return r(q + ".tipo", (float)tipo).r(q + ".corte", corte).r(q + ".res", res).r(q + ".cant", cant); }
  Arma& o(int i, int pie, float tono, float fino) { std::string q = "osc" + std::to_string(i); return r(q + ".pie", (float)pie).r(q + ".tono", tono).r(q + ".fino", fino); }
};
std::vector<Parche> todos() {
  std::vector<Parche> v; auto mete = [&](const Arma& a) { v.push_back(a.p); };
  mete(Arma("Dragón de copal", "Colchón").r("salida1.vol", 0.41f).r("salida2.vol", 0.41f).o(1, 2, 0, -.07f).o(2, 2, 0, .06f).o(3, 1, 0, .02f).o(4, 2, 0, .09f).o(5, 2, 7, -.04f).o(6, 3, 0, .03f)
    .c("osc1.sierra", "canal1.ent").c("osc2.sierra", "canal2.ent").c("osc3.cuad", "canal3.ent").c("ruido.rosa", "canal4.ent").r("canal4.nivel", .12f)
    .c("osc4.sierra", "canal9.ent").c("osc5.tri", "canal10.ent").c("osc6.sierra", "canal11.ent").r("canal11.nivel", .4f)
    .c("sumaA", "filtro1.ent").c("sumaC", "filtro2.ent").f(1, 0, 520, .22f, .42f).f(2, 0, 900, .12f, .35f).c("env1", "filtro1.mod").c("lfo1.tri", "filtro2.mod", .35f).adsr("env1", .9f, 3, .55f, 1.6f).r("lfo1.vel", .13f)
    .c("lfo2.tri", "grupo1.ancho", .3f).r("lfo2.vel", .31f).c("filtro1", "salida1.ent").c("filtro2", "salida2.ent").r("salida1.pan", -.45f).r("salida2.pan", .45f).adsr("salida1", .45f, 2, .85f, 1.8f).adsr("salida2", .7f, 2, .85f, 2.2f));
  mete(Arma("Bajo de obsidiana", "Bajo").r("salida1.vol", 0.72f).r("salida2.vol", 0.72f).r("modo", 0).o(1, 1, 0, 0).o(2, 1, 0, .08f).o(3, 0, 0, 0).r("grupo1.ancho", .42f).c("osc1.sierra", "canal1.ent").c("osc2.cuad", "canal2.ent").c("osc3.sierra", "canal3.ent").r("canal3.nivel", .6f)
    .c("sumaA", "filtro1.ent").f(1, 0, 240, .34f, .66f).r("filtro1.sat", .6f).r("filtro1.sigue", .5f).c("env1", "filtro1.mod").adsr("env1", .002f, .35f, .22f, .12f).c("filtro1", "salida1.ent").adsr("salida1", .002f, .6f, .8f, .09f));
  mete(Arma("Colibrí con cuernos", "Arpegio").r("salida1.vol", 0.95f).r("salida2.vol", 0.95f).o(1, 3, 0, 0).o(2, 2, 7, .03f).o(3, 4, 0, 0).c("osc1.tri", "canal1.ent").c("osc2.tri", "canal2.ent").r("canal2.nivel", .5f).c("osc3.seno", "osc1.mod", .12f)
    .c("sumaA", "filtro1.ent").f(1, 2, 1100, .3f, .42f).c("azar.sale1", "filtro1.mod").r("azar.vel", 9).c("filtro1", "salida1.ent").adsr("salida1", .002f, .5f, .15f, .6f).r("salida1.pan", -.35f)
    .c("sumaA", "filtro2.ent").f(2, 1, 900, .3f, .2f).c("lfo1.seno", "filtro2.mod").c("filtro2", "salida2.ent").r("salida2.pan", .45f).adsr("salida2", .002f, .22f, 0, .25f));
  mete(Arma("Ocho colas", "Secuencia").r("salida1.vol", 0.9f).r("salida2.vol", 0.9f).o(1, 2, 0, 0).o(2, 1, 0, .05f).c("osc1.cuad", "canal1.ent").c("osc2.sierra", "canal2.ent").c("sumaA", "filtro1.ent").f(1, 0, 380, .62f, .5f).c("env1", "filtro1.mod").c("lfo1.cuad", "env1.disp").r("lfo1.vel", 8).adsr("env1", .002f, .14f, 0, .1f)
    .c("filtro1", "canal5.ent").c("env2", "canal5.mod").c("lfo1.cuad", "env2.disp").adsr("env2", .002f, .2f, 0, .1f).c("sumaB", "salida1.ent").adsr("salida1", .002f, .5f, 1, .2f).c("azar.sale1", "grupo1.ancho", .7f).r("azar.vel", 8));
  mete(Arma("Grito pintado", "Efecto").r("salida1.vol", 0.54f).r("salida2.vol", 0.54f).r("modo", 1).o(1, 2, 0, 0).o(2, 2, 5, .2f).o(4, 3, 3, .1f).c("osc1.sierra", "anillo.ent1").c("osc2.seno", "anillo.ent2").c("osc4.seno", "osc2.mod", .35f).c("anillo", "filtro1.ent").f(1, 2, 700, .7f, .7f).c("lfo1.seno", "filtro1.mod").r("lfo1.vel", .45f)
    .c("filtro1", "corre.ent").r("corre.hz", 90).c("env1", "corre.mod", .4f).adsr("env1", 1.2f, 2, .2f, 1).c("corre.sube", "salida1.ent").c("corre.baja", "salida2.ent").r("salida1.pan", -.8f).r("salida2.pan", .8f).adsr("salida1", .05f, 1, .9f, 1).adsr("salida2", .05f, 1, .9f, 1));
  mete(Arma("Grana cochinilla", "Líder").r("salida1.vol", 0.74f).r("salida2.vol", 0.74f).r("modo", 0).r("deslizar", .09f).o(1, 2, 0, -.05f).o(2, 2, 0, .06f).o(3, 1, 0, 0).c("osc1.sierra", "canal1.ent").c("osc2.sierra", "canal2.ent").c("osc3.cuad", "canal3.ent").r("canal3.nivel", .5f)
    .c("sumaA", "filtro1.ent").f(1, 0, 1100, .38f, .4f).r("filtro1.sat", .5f).c("env1", "filtro1.mod").adsr("env1", .01f, .8f, .45f, .4f).r("lfo2.vel", 5.4f).r("lfo2.ret", .5f).c("lfo2.seno", "grupo1.nota", .009f).c("filtro1", "salida1.ent").adsr("salida1", .006f, .8f, .9f, .25f));
  mete(Arma("Coyote con alas", "Bajo").r("salida1.vol", 0.9f).r("salida2.vol", 0.9f).r("modo", 0).o(1, 1, 0, 0).o(2, 2, 0, 0).o(3, 0, 0, 0).c("osc2.seno", "osc1.mod", .22f).c("osc1.sierra", "canal1.ent").c("osc3.cuad", "canal2.ent").r("canal2.nivel", .55f).c("sumaA", "filtro1.ent").f(1, 0, 620, .45f, .55f).r("filtro1.sat", .9f).c("lfo1.seno", "filtro1.mod").r("lfo1.vel", 2.3f).c("filtro1", "salida1.ent").adsr("salida1", .003f, .5f, .9f, .12f));
  mete(Arma("Lluvia de puntos", "Textura").r("salida1.vol", 0.42f).r("salida2.vol", 0.42f).o(1, 3, 0, 0).o(2, 3, 7, .04f).o(3, 4, 0, -.03f).c("osc1.seno", "canal1.ent").c("osc2.seno", "canal2.ent").c("osc3.tri", "canal3.ent").c("env1", "canal1.mod").c("env2", "canal2.mod").c("env3", "canal3.mod")
    .c("azar.sale1", "env1.disp").c("azar.sale2", "env2.disp").c("lfo2.cuad", "env3.disp").r("azar.vel", 7).r("azar.suave2", .001f).r("lfo2.vel", 1.7f).adsr("env1", .002f, .25f, 0, .5f).adsr("env2", .002f, .3f, 0, .6f).adsr("env3", .002f, .5f, 0, .4f)
    .c("sumaA", "vocal.ent").r("vocal.fuerza", .35f).c("lfo1.seno", "vocal.mod").r("lfo1.vel", .2f).c("sumaA", "salida1.ent").c("vocal", "salida2.ent").r("salida1.pan", -.6f).r("salida2.pan", .6f).adsr("salida1", .05f, 1, 1, 1.5f).adsr("salida2", .05f, 1, 1, 1.5f));
  mete(Arma("Flor de istmo", "Metales").r("salida1.vol", 0.55f).r("salida2.vol", 0.55f).o(1, 2, 0, -.04f).o(2, 2, 0, .05f).o(3, 1, 0, 0).c("osc1.sierra", "canal1.ent").c("osc2.sierra", "canal2.ent").c("osc3.sierra", "canal3.ent").r("canal3.nivel", .5f).c("sumaA", "filtro1.ent").f(1, 0, 300, .12f, .58f).r("filtro1.sigue", .6f).c("env1", "filtro1.mod").adsr("env1", .07f, .5f, .6f, .25f).c("env2", "grupo1.nota", -.01f).adsr("env2", .001f, .09f, 0, .1f).c("filtro1", "salida1.ent").adsr("salida1", .03f, .6f, .85f, .22f));
  mete(Arma("Gubia caliente", "Líder").r("salida1.vol", 0.5f).r("salida2.vol", 0.5f).r("modo", 1).r("abre", .4f).o(1, 2, 0, 0).o(2, 3, 0, .05f).c("osc1.cuad", "canal1.ent").c("osc2.sierra", "canal2.ent").c("lfo1.tri", "grupo1.ancho", .7f).r("lfo1.vel", .7f).c("sumaA", "filtro1.ent").c("filtro1", "filtro2.ent").f(1, 0, 2600, .3f, .3f).f(2, 1, 160, .2f, 0).r("filtro1.sat", .8f).c("env1", "filtro1.mod").adsr("env1", .002f, .6f, .3f, .3f).c("filtro2", "salida1.ent").adsr("salida1", .003f, .5f, .9f, .2f));
  mete(Arma("Iguana que gira", "Retroalimentación").r("salida1.vol", 0.95f).r("salida2.vol", 0.95f).r("modo", 0).o(1, 1, 0, 0).o(4, 2, 7, 0).c("osc1.sierra", "canal1.ent").c("filtro1", "canal2.ent", -.55f).r("canal2.nivel", .85f).c("osc4.seno", "canal3.ent").r("canal3.nivel", .3f).c("sumaA", "filtro1.ent").f(1, 2, 420, .6f, .45f).c("azar.sale2", "filtro1.mod").r("azar.vel", 4).r("azar.suave2", .15f).c("filtro1", "osc4.mod", .1f).c("filtro1", "salida1.ent").adsr("salida1", .004f, .5f, 1, .3f));
  mete(Arma("Voz de barro", "Coro").r("salida1.vol", 0.43f).r("salida2.vol", 0.43f).o(1, 2, 0, -.06f).o(2, 2, 0, .07f).o(3, 1, 0, 0).c("osc1.sierra", "canal1.ent").c("osc2.cuad", "canal2.ent").c("osc3.sierra", "canal3.ent").c("ruido.altos", "canal4.ent").r("canal4.nivel", .15f).c("sumaA", "vocal.ent").r("vocal.boca", .3f).r("vocal.fuerza", 1).c("lfo1.tri", "vocal.mod", .5f).r("lfo1.vel", .17f).c("vocal", "filtro1.ent").f(1, 0, 4200, .05f, 0).r("lfo2.vel", 5).r("lfo2.ret", .6f).c("lfo2.seno", "grupo1.nota", .006f).c("filtro1", "salida1.ent").adsr("salida1", .25f, 1, .9f, .8f));
  return v;
}
const std::vector<Parche>& lista() { static const auto v = todos(); return v; }
}
int numFabrica() { return (int)lista().size(); }
Parche fabrica(int i) { return lista()[(size_t)i]; }
}
