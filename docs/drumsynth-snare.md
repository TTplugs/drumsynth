# drumsynth-snare · R1 para S2400

Dos resonancias de distinta duración modelan el cuerpo de la caja y se combinan con el ruido del bordón.

[Compilación e instalación](../README.md) · [Mediciones R1](drumsynth-snare-resultados.txt)

## Prueba de escucha

1. Empieza con Pitch y Oct a cero, AmpAtk a cero, AmpDec a 0,80 y AmpRel a 0,60. Deja Cutoff abierto y Drive, Reso, FEnv y Dist a cero. Prueba Tone a 0, 0,50 y 1 con golpes de igual velocidad. A la izquierda domina el parche. Hacia la derecha aumenta el bordón y se prolonga su caída.
2. Alterna velocidades MIDI 32 y 127. En golpes fuertes el filtro del bordón se abre más. Prueba un redoble suave con Tone a 0,90 y unos 50 ms de separación entre golpes.
3. Cambia Pitch a +7 y vuelve a cero. Pitch y Oct afinan el parche. Cambiar la nota MIDI solo dispara la caja. Para escuchar las caídas internas usa tiempos de amplitud suficientemente largos. Con AmpDec y AmpRel al mínimo la envolvente general corta pronto el sonido.
4. Si comparas con la versión anterior, empieza con el volumen de escucha bajo. Los ajustes guardados conservan los mandos, pero cambia el timbre.

## Panel

| Página | A | B | C | D |
|---|---|---|---|---|
| 1 | Pitch | Oct | Tone | AmpAtk |
| 2 | AmpDec | AmpRel | FType | Cutoff |
| 3 | Reso | Drive | FEnv | FAtk |
| 4 | FDec | FRel | DType | Dist |

## Modelo

Sin transposición, las dos resonancias se sitúan en 220 y 349,8 Hz con constantes de caída de 310 y 86 ms. La segunda se atenúa en el extremo agudo para evitar reflejos. El bordón utiliza ruido filtrado y una envolvente de 55 a 200 ms según Tone. La mezcla de ambas vías se ajusta con una curva de potencia constante antes del filtro y de la envolvente general. Se conserva la cola de un golpe anterior durante la rampa de entrada de 1,5 ms. Son decisiones de diseño para una caja sintética.

## Comprobaciones

Dos compilaciones idénticas para Linux ARM64. En QEMU se midió el nivel RMS de las primeras 8192 muestras con cinco posiciones de Tone entre 0 y 1. La diferencia entre los niveles máximo y mínimo fue la siguiente.

| Versión | Velocidad 32 | Velocidad 127 |
|---|---|---|
| Anterior a 48 kHz | 2,74 dB | 2,74 dB |
| Variante de una resonancia a 48 kHz | 0,70 dB | 0,86 dB |
| R1 a 48 kHz | 0,73 dB | 1,15 dB |
| R1 a 44,1 kHz | 0,76 dB | 1,18 dB |

Se eligió R1 por la contribución de la segunda resonancia al ataque. En la prueba a 48 kHz con Tone a cero y velocidad 127, la componente de 349,8 Hz bajó 8,82 dB respecto al nivel de su ventana entre ataque y cola. La comparación usa niveles normalizados y no mide sonoridad percibida.

A ambas frecuencias, el evento en la muestra 79 produjo audio en la 80 tras el filtro. Los golpes separados entre bloques y disparados con otra nota MIDI dieron las mismas muestras. Al redisparar se conservó la muestra de la cola anterior. La variación de nivel de ocho golpes suaves fue de 0,34 dB a 48 kHz y 0,38 dB a 44,1 kHz. También se comprobó el paso estéreo con velocidad cero. La prueba de fallo de reserva y reintento se hizo en una copia instrumentada.

En [el registro de medidas](drumsynth-snare-resultados.txt), las versiones 0, 1 y 2 corresponden al original, R1 y la alternativa de una resonancia. BAND registra nivel, pico y energía en 100–600 Hz y 2–12 kHz para las primeras y últimas 2048 muestras. El binario previo comparado tenía SHA-256 55fd1a32e5fbf7ef7f4ec7ace23a1621a373680a07b627806c38cd2ee36b0179.

Falta escuchar la caja en la S2400 y comprobar el panel y el consumo de CPU en la tarjeta física.

Código base [TTplugs/drumsynth](https://github.com/TTplugs/drumsynth/tree/8e54e114b7bd8e07b05164d91c87f53394904d63).
