# Alebrije Modular, by Natural Waves: especificación de función

Referencia de comportamiento (manual público del Modular V 3.0 que envió Mitzon). Nombre, arte, código y sonidos propios. No copiar textos ni gráficos del manual. No afirmar que suena igual sin comparación medida.

## Motor
- 16 voces de inicio (32 si el CPU lo permite); una voz, unísono, acordes; legato, redisparo, portamento y glissando.
- Los módulos de sonido existen por voz. Secuenciador y efectos son globales. Un grupo de osciladores en modo LFO es global.
- Solo se calcula lo que esté conectado a una salida.
- Cada entrada tiene su cantidad, de -1 a +1 (cero al centro).
- Retroalimentación libre entre módulos, con una muestra de retraso; evitar denormales y explosiones.

## Osciladores (3 grupos de 3)
- Grupo: afinación (semitonos ±1 oct, u octavas/quintas ±6 oct), ancho, 3 FM (2 exponenciales, 1 lineal), 2 PWM, seguimiento de teclado 1-4 / fijo / LFO, secuencia 1-4. FM máx. ±4 oct.
- Oscilador: rango bajo/32/16/8/4/2, tono ±12 semitonos, fino ±1 semitono, 2 FM, sync suave/duro con fuente. Salidas sierra, triángulo, cuadrada, seno, y disparo.

## Filtros (3, tipo elegible)
- Graves 24 (escalera, resonante); agudos 24 (sin resonancia); banda o rechazo 24 (ancho 1/3 a 3 oct, entrada de ancho); multi 12 (graves, banda, muesca, agudos, repisa baja/alta, campana con ganancia).
- 3 entradas de modulación, ±9 oct; seguimiento de teclado y de secuencia.

## Modulación
- 6 ADSR con disparo. Retardo de disparo doble: independiente, paralelo, serie.
- 2 LFO: retardo, entrada gradual, ancho, FM, PWM, sync al tempo, 5 salidas (incluye azar) y disparo.
- 2 muestreos (reloj interno o disparo, suavizado). 4 seguidores de volumen con comparador (disparo positivo y negativo).

## Audio
- 16 amplificadores: volumen, modulación, inversión, saturación suave, enlace con el siguiente (la suma sale por el primero). Los 4 últimos lineales, los demás exponenciales.
- 2 salidas: AHDSR con pendiente intermedia (tiempo y nivel), paneo, saturación, modulación de amplitud, salida de envolvente, disparo al terminar.
- Ruido blanco y rosa (2 generadores independientes por color), graves y agudos de 6 dB con entrada propia.
- Anillo (con seno interno si falta la segunda entrada), desplazador de frecuencia, filtro vocal.

## Secuenciador y efectos
- Función de referencia: 8 pasos, 3 líneas y una cuarta que las encadena (16/24 pasos) o alterna; repetir paso, siguiente paso elegible o al azar, suavizado por línea, disparo por paso, ida y vuelta.
- Nuestro diseño: 4 líneas independientes de hasta 24 pasos; falta agregar repetir, saltar, azar y suavizado.
- Orden fijo: banco de 14 filtros (80 a 5600 Hz y extremo agudo; nivel y ancho), coro (3 tipos) o fase (6/12 etapas), eco estéreo con cruces y sync.
- Cada efecto puede aplicarse a la salida 1, la 2 o ambas.

## Estado (0.95)
Hecho: todo lo anterior. Cada filtro tiene 3 modulaciones y cada grupo 3 notas; el teclado es fuente de cables (nota, fuerza, golpe, rueda, presión) y tambien el audio externo; repetir y saltar pasos; tramo extra en las salidas; sincronia suave y dura; deslizar por semitonos; 8, 16 o 32 voces.
Diferente a la referencia: seguimiento de teclado con umbral y pivote (aqui se hace con cables), 64 voces, enlace entre canales (aqui se hace con un cable de suma a canal), asignar controladores dentro del plugin (lo hace el DAW).
