# WAVE-X+: estudio para liberar flash y RAM (estado en la 2.1.29)

*Copyright (C) 2026 Manuel - EA7JRS, GPL-3.0-or-later.*

[English](../en/MEMORY_STUDY.md) · [Índice](../README.md)

El estudio empezó el 25 de diciembre de 2026 sobre la 2.1.17, cuando la flash de programa tenía 13,4 KB libres y a la pila le sobraban 24 bytes. El estudio original, con el reparto detallado por bloques, está en el Claude Doc «WAVE-X+: estudio para liberar flash y RAM». Este documento recoge lo hecho fase a fase, lo medido en la radio y lo que queda para terminarlo.

## 1. Dónde estamos

| Zona | 2.1.17 (inicio) | 2.1.29 (hoy) |
|---|---|---|
| Programa en flash (0x0300C000, 880 KB) | 866,6 KB usados, **13,4 KB libres** | 750,6 KB usados, **129,4 KB libres** |
| RAM principal (0x10000 a 0x43A00, 206,5 KB) | margen de pila **24 bytes** | margen de pila **16 708 bytes** |
| Memoria del módem libre (0x18004F90, 11,8 KB) | sin usar | 11 272 bytes en uso (búferes fríos), 856 de reserva vigilada |
| Ventana del códec AMBE en RAM (0x43A00, 81,5 KB) | ocupada por el códec | sigue ocupada (ver fase 4) |
| Lectura de la flash de programa | 1 bit, reloj ÷4 (como la deja el cargador) | **4 bits, reloj ÷2** (2.1.28), comprobada al encender |

Medido con el compilador C-SKY real (`csky-elf-size`, `tools/stack_depth.sh`).

## 2. Fases hechas

| Fase | Versión | Qué | Resultado | En la radio |
|---|---|---|---|---|
| 0 | 2.1.18 | Codificador IMBE de terceros fuera (nadie lo llamaba), tablas duplicadas, orden del enlazador, sin tablas de salto fuera del camino de señal; quitadas la app SCOPE y el APRS de 300 bd | flash libre 13,4 → 44,1 KB; pila 24 → 7 900 bytes | probada (EA7JRS, 2026-12-25) |
| 1 | 2.1.19 | Búferes del bucle principal en la memoria libre del módem (`COLD_RAM`, `src/coldram.h`), con reserva vigilada («Cold ok» en *Radio check*) | pila 7 900 → 19 172 bytes | probada |
| 2 | 2.1.20 | Fuentes e iconos sin filas ni columnas vacías (sin descompresor) | programa 853,7 → 818,0 KB; flash libre 44,5 → 79,3 KB | probada |
| 3 | 2.1.21 | Símbolos APRS (192) a la flash de datos, los escribe el instalador; logo de About fuera | programa 818,0 → 750,5 KB; flash libre 79,3 → 145,3 KB | probada |
| 4a | 2.1.28 | El códec AMBE ejecutado donde está en la flash, solo para medir (*Radio check > OK*, *Codec test*); el instalador escribe el hueco ya reubicado | ver tabla de la fase 4 | medida (2026-12-26) |
| 4a-2 | 2.1.28 | Flash de programa leída de 4 en 4 bits (`src/xip.c`), comprobada al encender, lenta antes de cada reinicio, SK2 al encender la deja lenta | código fuera de caché 3-9 veces más rápido; cuesta 148 bytes de RAM y 1,2 KB de flash | medida y en uso (2026-12-26) |

Desde la fase 3 la flash libre ha bajado de 145,3 a 129,4 KB con las funciones nuevas de la 2.1.22 a la 2.1.29.

## 3. Fase 4: el códec AMBE desde la flash

El códec AMBE de Baofeng (83 KB) se copia al arrancar a una ventana de 81,5 KB de RAM y corre allí. Si pudiera correr desde la flash, esos 81,5 KB quedarían libres (la fase 4b).

Medido por EA7JRS con *Codec test*, milisegundos por trama de 20 ms (media / peor):

| Dónde | Decodificar | Codificar |
|---|---|---|
| RAM (como hoy) | 3,8 / 4,2 | 13,2 / 13,7 |
| Flash lenta | 12,9 / 14,0 | 74,3 / 75,3 |
| Flash rápida (2.1.28) | 4,3 / 4,6 | 20,0 / 20,4 |

Mismo sonido y mismos bits en los tres casos. **Decodificar desde la flash rápida sirve; codificar no** (20 ms de cada 20: no deja tiempo para nada más). La fase 4b entera, tal como se planteó, no se puede hacer.

**2.1.43: la cola de emisión del texto con las UV-32** (`wxtext.c`) guarda los bits (128 bytes) y no los símbolos (8 192): 8 052 bytes de RAM menos, el margen de pila de 8 876 a 16 928 bytes, 176 bytes de flash. De paso arregla los textos de más de 25 caracteres, que se pisaban a sí mismos en la cola.

## 4. Lo que queda para terminar el estudio

En orden propuesto; cada punto, con su descripción previa y un firmware de prueba antes de fusionar.

1. **Cerrar la 4a-2 en la lista de pruebas**: reinstalar desde el instalador con la flash rápida activa y comprobar que la radio arranca sin quitar la batería; FM con micrófono como antes. Queda sin cubrir un cuelgue que acabe en el reinicio del vigilante (no se sabe si conserva el divisor; se sale apagando y encendiendo): medirlo provocando uno en un firmware de prueba.
2. **Fase 4b parcial, solo el decodificador desde la flash**: separar del código del códec lo que solo usa el decodificador, dejarlo en la flash y mantener en RAM el codificador. Primero, análisis estático (qué funciones usa cada lado, cuántos KB libera; el de la 4a ya tiene el árbol de llamadas de las siete entradas). Solo vale la pena si libera más de ~20 KB de RAM. Obliga a reinstalar con el instalador (hueco nuevo).
3. **Tablas del códec en la flash** (unos 12 KB de la memoria del módem): medir con *Codec test* si leerlas desde la flash rápida retrasa la decodificación o la codificación.
4. **Quitar del hueco del códec los 11,6 KB que WAVE-X+ nunca llama** (flash del hueco, no del programa): solo si hace falta sitio en el hueco.
5. **Fase 5, reagrupar el código**: con la flash rápida el coste de no estar en la caché bajó mucho, así que hay que **volver a medir** las dos palancas que se descartaron por procesador: camino de señal en `-Os` y LTO (−9,6 a −16,7 KB de flash, medido en la 2.1.17). Medir la carga del procesador en DMR, P25 fase 2 y M17 con cada una.
6. **Cerrar el estudio**: tabla final de flash, RAM y pila; quitar de *Codec test* lo que solo servía para medir, si Manuel quiere.

Lo descartado: comprimir con descompresor (las fases 2 y 3 dieron más sin él), mover a la flash de datos el logo de arranque (decisión de Manuel), y la 4b entera (codificar no llega).
