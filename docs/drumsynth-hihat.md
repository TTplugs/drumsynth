# drumsynth-hihat · R1 para S2400

Dos bandas resonantes de ruido con excitaciones independientes definen el brillo y el cuerpo del charles.

[Compilación e instalación](../README.md) · [Mediciones R1](drumsynth-hihat-resultados.txt)

## Prueba de escucha

1. Pon Pitch y Oct a cero, AmpAtk a cero, AmpDec a 0,80 y AmpRel a 0,60. Abre Cutoff y deja Drive, Reso, FEnv y Dist a cero. Prueba Tone a 0, 0,50 y 1 con golpes de igual velocidad. Escucha cómo pasa de un ataque metálico corto a un siseo más largo.
2. Prueba AmpDec a 0,25 y AmpRel a 0,15 para un charles cerrado. Vuelve a los valores del primer paso para comparar la cola. Todas las notas MIDI disparan el mismo instrumento y la velocidad regula el nivel.
3. Alterna golpes suaves y fuertes, toca redobles y mueve Pitch entre −12 y +12. Comprueba en la tarjeta si hay chasquidos, silbidos o cortes. Iguala de oído el volumen para comparar con la versión anterior.

## Panel

| Página | A | B | C | D |
|---|---|---|---|---|
| 1 | Pitch | Oct | Tone | AmpAtk |
| 2 | AmpDec | AmpRel | FType | Cutoff |
| 3 | Reso | Drive | FEnv | FAtk |
| 4 | FDec | FRel | DType | Dist |

## Modelo

Dos bandas resonantes de ruido con excitaciones independientes sustituyen a la onda rectangular y el ruido de la versión inicial. La banda estrecha aporta el ataque metálico y cae con una constante de 74 ms. La ancha aporta aire y cae en 215 ms. Actúa también la envolvente general. Con afinación neutra, Tone mueve sus centros de 3,3 a 5,7 kHz y de 8,3 a 11,7 kHz y cruza los niveles. Pitch y Oct desplazan ambas bandas. En los extremos la transposición se comprime de forma gradual para mantener los centros bajo el 44 % de la frecuencia de muestreo. El redisparo deja salir la cola anterior durante 1,5 ms.

## Comprobaciones

Dos compilaciones ARM64 idénticas. Se ejecutaron en QEMU el original (0), R1 (1) y una variante de cuatro pulsos con corrección PolyBLEP añadidos al ruido (2). Se probaron siete afinaciones de −36 a +36 en pasos de 12 y cinco posiciones de Tone. La tabla muestra, con Pitch y Oct a cero y velocidad 96, el mayor porcentaje de energía concentrado en una sola celda de la FFT entre las cinco posiciones. Se usaron las primeras 2048 muestras con ventana Hann, excluyendo la continua.

| Frecuencia | Original | R1 | Con pulsos |
|---|---|---|---|
| 44,1 kHz | 38,08 % | 5,91 % | 4,68 % |
| 48 kHz | 31,03 % | 6,81 % | 10,16 % |

R1 ofrece resultados más parecidos entre frecuencias y evita cuatro osciladores. La medida orienta sobre picos tonales y no garantiza la ausencia de silbidos. En [el registro de medidas](drumsynth-hihat-resultados.txt), BAND indica el RMS de 8192 muestras, el pico espectral relativo del ataque, los centroides y el porcentaje de energía desde 7 kHz en las primeras y últimas 2048 muestras.

En ocho golpes suaves seguidos, el nivel varió 0,27 dB a 44,1 kHz y 0,28 dB a 48 kHz. El evento de la muestra 79 produjo audio en la 80 tras el filtro. Se comprobó el paso estéreo, la continuidad al dividir bloques y la cola al redisparar. La prueba de fallo de reserva, liberación y reintento usó una copia instrumentada. Quedan pendientes la escucha, el panel y el consumo de CPU en la S2400.

Código base [TTplugs/drumsynth](https://github.com/TTplugs/drumsynth/tree/8e54e114b7bd8e07b05164d91c87f53394904d63).
