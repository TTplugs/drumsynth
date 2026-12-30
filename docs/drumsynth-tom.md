# drumsynth-tom · R1 para S2400

Las resonancias a 1,59 y 2,14 veces la fundamental decaen de forma independiente.

[Compilación e instalación](../README.md) · [Mediciones R1](drumsynth-tom-resultados.txt)

## Prueba de escucha

1. Pon Pitch y Oct a cero, Tone a 0,80, AmpAtk a cero y AmpDec y AmpRel a 1. Deja Cutoff abierto y Drive, Reso, FEnv y Dist a cero. Alterna velocidades MIDI 32 y 127. En los golpes fuertes se oye mejor cómo baja la afinación tras el ataque.
2. Sube Pitch a +12. La cola debe pasar de 110 a 220 Hz. Cambiar la nota MIDI solo dispara el golpe. La afinación depende de Pitch y Oct.
3. Vuelve a Pitch cero. Compara Tone a 0,15 y a 0,85. Al subirlo aumentan el nivel y la duración de las resonancias del aro y del parche. Con tiempos muy cortos de amplitud se aprecia menos la diferencia.
4. Prueba un redoble con fuerza creciente y escucha si aparecen cortes. Iguala de oído el volumen si comparas R1 con la versión anterior.

## Panel

| Página | A | B | C | D |
|---|---|---|---|---|
| 1 | Pitch | Oct | Tone | AmpAtk |
| 2 | AmpDec | AmpRel | FType | Cutoff |
| 3 | Reso | Drive | FEnv | FAtk |
| 4 | FDec | FRel | DType | Dist |

## Modelo

El cuerpo sigue la envolvente general. Las otras dos resonancias tienen frecuencias de 1,59 y 2,14 veces la fundamental y constantes de caída adicionales de 42 a 234 ms y de 18 a 102 ms según Tone. La subida inicial es del 18 % multiplicado por el cuadrado de la velocidad normalizada y se desvanece con una constante de 19 ms. Es una elección de síntesis para simular la relajación del parche. Al redisparar se atenúa el final del golpe anterior durante 1,5 ms.

## Comprobaciones

Dos compilaciones idénticas para ARM64. En QEMU se probaron el original (v0), R1 (v1) y una variante de armónicos enteros con caídas independientes (v2). En [el registro de medidas](drumsynth-tom-resultados.txt) cada fila MODE compara dos ventanas Hann de 4096 muestras a partir de las muestras 0 y 12288. La frecuencia se estima por avance de fase con un desplazamiento de 1024 muestras. Es una medida promediada y no el valor instantáneo al inicio. Los niveles se miden en las frecuencias nominales de cada modelo respecto al cuerpo.

Con Tone a 0,80, Pitch a cero y velocidad 127 a 48 kHz se midieron estos cambios entre ataque y cola.

| Versión | Frecuencia (Hz) | Segunda resonancia (dB) | Tercera resonancia (dB) |
|---|---|---|---|
| Original | 110,00 → 110,00 | −8,97 → −8,96 | −13,31 → −13,31 |
| Armónicos con caída | 110,00 → 110,00 | −10,67 → −21,78 | −15,79 → −21,09 |
| R1 | 111,73 → 110,00 | −10,46 → −21,64 | −17,89 → −41,98 |

A 44,1 y 48 kHz la cola de R1 quedó a menos de 0,01 Hz del objetivo de 110 o 220 Hz para las dos velocidades ensayadas. Los ocho golpes de velocidad creciente aumentaron de nivel. También se verificaron el paso estéreo, la igualdad de muestras al dividir bloques y la continuidad en el redisparo. El evento de la muestra 79 produjo audio en la 80 tras el filtro. Una copia instrumentada superó la prueba de fallo de reserva, reintento y liberación de memoria.

Queda pendiente comprobar la escucha, el panel y el consumo de CPU en la S2400.

Código base [TTplugs/drumsynth](https://github.com/TTplugs/drumsynth/tree/8e54e114b7bd8e07b05164d91c87f53394904d63).
