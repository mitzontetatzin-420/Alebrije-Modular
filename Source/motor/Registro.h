// Tabla unica de modulos, perillas y agujeros. La usan el motor, la pantalla y el proyecto guardado.
#pragma once
#include <string>
#include <unordered_map>
#include <vector>
namespace ale {
constexpr int N = 16;           // muestras por bloque interno
enum class Tipo { Osc, Mez, Env, Lfo, Ruido, Azar, Filtro, Salida, Vocal, Anillo, Corre, Sec, Seg, Ret, Tecla };
enum class Esc { Lin, Exp, Op };
struct Param {
  std::string id, nombre; float def, min, max; Esc esc; std::string unidad; std::vector<std::string> ops; bool autom = true;
  float real(float v) const; float norm(float r) const; std::string texto(float v) const;
};
struct Entrada { std::string id, nombre; float cant; };  // cant: cantidad al conectar un cable
struct Salida { std::string id, nombre; };
struct Nodo { Tipo tipo; int num, par, par2; std::vector<int> ent; int sal, nSal; };
struct Registro {
  std::vector<Param> params; std::vector<Entrada> ents; std::vector<Salida> sals; std::vector<Nodo> nodos; std::vector<int> duenio;
  int p(const std::string&) const; int e(const std::string&) const; int s(const std::string&) const;
  std::unordered_map<std::string, int> ip, ie, is;
};
const Registro& reg();
struct Cable { int s, e; float cant; int color; };
struct Parche { std::string nombre = "Nuevo", clase = "Vacío"; std::vector<float> v; std::vector<Cable> cables; };
Parche vacio();
int numFabrica();
Parche fabrica(int i);
}
