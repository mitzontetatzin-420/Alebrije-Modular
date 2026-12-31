#pragma once
// Listas compartidas por el motor, el plugin y la pantalla. Sin JUCE.
#include <array>
#include <cstddef>
namespace icp {
enum Perilla { MEZCLA, BRILLO, ATAQUE, CAIDA, SOSTEN, RELAJA, DESAFINE, TONO, FILTRO, RESO, DRIVE, VIBRATO, TREMOLO, VIENTO, DELAY, DELAYFB, REVERB, REVTAM, CONGELAR, VOLUMEN, N_PERILLAS };
struct InfoPerilla { const char *id, *nombre; float def; const char* ayuda; };
inline constexpr std::array<InfoPerilla, N_PERILLAS> PERILLAS{{
  {"mezcla", "Mezcla A/B", 0.f, "Pasa del estilo A al estilo B"},
  {"brillo", "Brillo", .5f, "Qué tan clara u opaca es la cuerda"},
  {"ataque", "Ataque", .05f, "Qué tan de golpe entra"},
  {"caida", "Caída", .55f, "Cuánto tarda en apagarse"},
  {"sosten", "Sostén", .6f, "Cuánto se queda sonando"},
  {"relaja", "Final", .4f, "Cuánto dura al soltar"},
  {"desafine", "Desafine", .2f, "Grosor entre osciladores"},
  {"tono", "Subir tono", 0.f, "Sube hasta una octava"},
  {"filtro", "Filtro", .8f, "Abre o cierra el sonido"},
  {"reso", "Resonancia", .15f, "Chiflido del filtro"},
  {"drive", "Distorsión", .1f, "Saturación"},
  {"vibrato", "Vibrato", 0.f, "Temblor de afinación"},
  {"tremolo", "Trémolo", 0.f, "Temblor de volumen"},
  {"viento", "Viento", 0.f, "Soplo de ruido"},
  {"delay", "Delay", .15f, "Cantidad de eco"},
  {"delayfb", "Repeticiones", .4f, "Cuántas veces repite el eco"},
  {"reverb", "Reverb", .25f, "Espacio"},
  {"revtam", "Tamaño", .6f, "Tamaño del espacio"},
  {"congelar", "Congelar", 0.f, "Arriba de la mitad, el espacio se queda infinito"},
  {"volumen", "Volumen", .7f, "Volumen general"},
}};
enum Gesto { D_ALTURA, D_PUNO, D_PINZA, D_GIRO, D_CERCA, D_LADOS, I_ALTURA, I_PUNO, I_PINZA, I_GIRO, I_CERCA, I_LADOS, SEPARAR, POSE1, POSE2, POSE3, POSE4, POSE5, POSE6, N_FUENTES,
  HILOS = N_FUENTES, TENSION, ENERGIA, HILO1, HILO2, HILO3, HILO4, HILO5, ACORDE, GOLPE_D, GOLPE_I, N_GESTOS };
struct InfoGesto { const char *id, *nombre; };
inline constexpr std::array<InfoGesto, N_GESTOS> GESTOS{{
  {"d_altura", "Der: Altura"}, {"d_puno", "Der: Cerrar el puño"}, {"d_pinza", "Der: Pulgar + índice"}, {"d_giro", "Der: Inclinar"}, {"d_cerca", "Der: Acercar"}, {"d_lados", "Der: A los lados"},
  {"i_altura", "Izq: Altura"}, {"i_puno", "Izq: Cerrar el puño"}, {"i_pinza", "Izq: Pulgar + índice"}, {"i_giro", "Izq: Inclinar"}, {"i_cerca", "Izq: Acercar"}, {"i_lados", "Izq: A los lados"},
  {"separar", "Separar las manos"}, {"pose1", "Pose 1"}, {"pose2", "Pose 2"}, {"pose3", "Pose 3"}, {"pose4", "Pose 4"}, {"pose5", "Pose 5"}, {"pose6", "Pose 6"},
  {"hilos", "Hilos"}, {"tension", "Hilos: Tensión"}, {"energia", "Hilos: Movimiento"}, {"hilo1", "Hilo pulgar"}, {"hilo2", "Hilo índice"}, {"hilo3", "Hilo medio"}, {"hilo4", "Hilo anular"}, {"hilo5", "Hilo meñique"},
  {"acorde", "Acorde con dedos"}, {"golpe_d", "Manotazo derecho"}, {"golpe_i", "Manotazo izquierdo"}}};
inline constexpr int N_ESTILOS = 6;
struct InfoEstilo { const char *nombre, *frase; };
inline constexpr std::array<InfoEstilo, N_ESTILOS> ESTILOS{{{"ARPA", "cuerda real pulsada"}, {"CHELO", "cuerda real frotada"}, {"OSCURO", "electrónico y pesado"}, {"CRISTAL", "campana digital"}, {"VAPOR", "coro de aire"}, {"METAL", "industrial, inarmónico"}}};
inline constexpr int N_ESCALAS = 7;
inline constexpr std::array<const char*, N_ESCALAS> ESCALAS{"Menor", "Mayor", "Frigia", "Dórica", "Menor armónica", "Pentatónica menor", "Árabe"};
inline constexpr int GRADOS[N_ESCALAS][8] = {{7,0,2,3,5,7,8,10},{7,0,2,4,5,7,9,11},{7,0,1,3,5,7,8,10},{7,0,2,3,5,7,9,10},{7,0,2,3,5,7,8,11},{5,0,3,5,7,10,0,0},{7,0,1,4,5,7,8,11}};
inline int notaGrado(int escala, int g) { const int n = GRADOS[escala][0]; int o = 0; while (g >= n) { g -= n; o += 12; } return o + GRADOS[escala][1 + g]; }
constexpr int N_POSES = 6;
// Botones que puede apretar una pose. En una ruta van despues de las perillas
enum Boton { B_ESTILO_A, B_ESTILO_B, B_SONIDO_SIG, B_SONIDO_ANT, B_HILOS, B_SILENCIO, N_BOTONES };
struct InfoBoton { const char *id, *nombre; };
inline constexpr std::array<InfoBoton, N_BOTONES> BOTONES{{{"b_estilo_a", "Otro estilo en A"}, {"b_estilo_b", "Otro estilo en B"}, {"b_sonido_sig", "Siguiente sonido"}, {"b_sonido_ant", "Sonido anterior"}, {"b_hilos", "Hilos sí / no"}, {"b_silencio", "Silencio"}}};
constexpr int MAX_RUTAS = 1;                       // un gesto, una accion
struct Ruta { int destino = -1; float cant = 0; };  // cant de -1 a 1; negativa = al revés
using Mapa = std::array<std::array<Ruta, MAX_RUTAS>, N_FUENTES>;
inline Mapa mapaDeFabrica() { Mapa m{}; m[D_ALTURA][0] = {FILTRO, .5f}; m[D_PUNO][0] = {DRIVE, .6f}; m[I_ALTURA][0] = {REVERB, .5f}; m[I_PUNO][0] = {MEZCLA, 1.f}; m[POSE1][0] = {CONGELAR, 1.f}; m[POSE2][0] = {N_PERILLAS + B_ESTILO_A, 1.f}; return m; }
// Pone una accion en un gesto y la quita de cualquier otro: una accion, un gesto
inline void asigna(Mapa& m, int g, Ruta r) { for (auto& x : m) if (r.destino >= 0 && x[0].destino == r.destino) x[0] = {}; m[(size_t)g][0] = r; }
}
