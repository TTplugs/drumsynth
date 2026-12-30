# drumsynth-kick · R1 para S2400

Tone controla el barrido inicial de hasta 36 semitonos. Su caída es independiente de la envolvente de volumen.

[Compilación e instalación](../README.md) · [Mediciones R1](drumsynth-kick-resultados.txt)

## Prueba de escucha

1. Pon Pitch y Oct a cero, Tone a 0,50, AmpAtk a cero, AmpDec a 0,70 y AmpRel a 0,95. Deja Cutoff abierto y Drive, FEnv y Dist a cero. Alterna golpes suaves y fuertes. La cola debe mantenerse en 55 Hz.
2. Compara AmpDec a 0,25 y 0,95. Si acortas también AmpRel al mínimo quizá el sonido termine antes de oír la afinación final.
3. Prueba Tone a 0, 0,50 y 1. A cero el tono se mantiene fijo. Al subirlo aumenta el barrido inicial y el brillo del clic y del segundo armónico. Prueba Pitch a +7 con Oct a cero para una cola de unos 82,41 Hz. Con Pitch a cero y Oct a +1 suena a 110 Hz.
4. Dispara notas MIDI diferentes con la misma velocidad. Deben dar el mismo golpe. Prueba dos seguidos para comprobar el ataque. Los ajustes guardados pueden cambiar de sonido porque se ha sustituido la curva de afinación anterior.

## Panel

| Página | A | B | C | D |
|---|---|---|---|---|
| 1 | Pitch | Oct | Tone | AmpAtk |
| 2 | AmpDec | AmpRel | FType | Cutoff |
| 3 | Reso | Drive | FEnv | FAtk |
| 4 | FDec | FRel | DType | Dist |

## Diseño y comprobaciones

El oscilador integra la frecuencia de una envolvente exponencial independiente del volumen. En cada golpe Tone determina un barrido de 0 a 36 semitonos y una constante de tiempo de 16 a 28 ms. Son ajustes de diseño. Se conserva el clic de ruido de 4 ms. El segundo armónico se atenúa al acercarse a Nyquist. Cada golpe reinicia las fases, las envolventes, el filtro y la semilla del clic. La voz sigue siendo monofónica.

Dos compilaciones ARM64 idénticas. En QEMU a 48 kHz se midió el primer periodo completo entre cruces ascendentes después de 4,5 ms y la frecuencia media de la cola a partir de 240 ms, con Tone a 0,50 y AmpRel a 0,95.

| Velocidad | AmpDec | Ataque previo (Hz) | Ataque R1 (Hz) | Cola previa (Hz) | Cola R1 (Hz) |
|---|---|---|---|---|---|
| 40 | 0,25 | 54,21 | 115,23 | 54,50 | 55,00 |
| 127 | 0,25 | 39,37 | 115,23 | 54,50 | 55,00 |
| 40 | 0,95 | 53,34 | 115,23 | 54,41 | 55,00 |
| 127 | 0,95 | 49,85 | 115,23 | 50,99 | 55,00 |

A 44,1 y 48 kHz, dos golpes de igual velocidad en las notas 36 y 72 coincidieron durante las 216 muestras comparadas. El primer evento se programó en la muestra 79 y la salida del filtro empezó en la 80. La salida fue idéntica en un bloque de 512 o en dos de 295 y 217. Se verificó el paso estéreo con velocidad cero. La prueba de reserva fallida y reintento se hizo en una copia instrumentada.

La comparación usó el binario previo con SHA-256 fd9f63428907551dcfa73d7ce50ed76c2f4abafcea795604b32bc918abd6027c. Se mantiene la arquitectura sintética del original. Falta probar en la tarjeta la escucha, el panel y el consumo de CPU.

Código base [TTplugs/drumsynth](https://github.com/TTplugs/drumsynth/tree/8e54e114b7bd8e07b05164d91c87f53394904d63).
