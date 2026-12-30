# drumsynth-clap · R1 para S2400

Ráfagas de ruido con separación ajustada por Tone y una cola independiente.

[Compilación e instalación](../README.md) · [Mediciones R1](drumsynth-clap-resultados.txt)

## Prueba de escucha

1. Pon Pitch y Oct a cero, AmpAtk, AmpDec y AmpRel al mínimo, Cutoff abierto y Drive, Reso, FEnv y Dist a cero. Prueba Tone a 0, 0,50 y 1 con golpes aislados de igual velocidad. El primer impacto permanece en su sitio y el resto se abre.
2. Sube AmpDec a 0,80 y AmpRel a 0,60. Escucha cómo aparece la cola tras el grupo. Si quieres una palma seca, baja ambos mandos.
3. Varía Pitch para cambiar el color y vuelve a cero. La nota MIDI solo dispara y la velocidad regula el nivel. Toca varios golpes seguidos y comprueba la escucha en mono. Si el siguiente golpe llega antes del final del grupo, sustituye al anterior con una transición de 1,5 ms.

## Panel

| Página | A | B | C | D |
|---|---|---|---|---|
| 1 | Pitch | Oct | Tone | AmpAtk |
| 2 | AmpDec | AmpRel | FType | Cutoff |
| 3 | Reso | Drive | FEnv | FAtk |
| 4 | FDec | FRel | DType | Dist |

## Modelo

Cada disparo fija la separación según Tone. El ruido parte de una semilla reproducible al activar el plugin. Dos bandas centradas en 1250 y 4700 Hz con afinación neutra tienen ataques de 0,35 y 1,2 ms. La envolvente de amplitud mantiene el nivel objetivo hasta 6 ms después del inicio de la cuarta ráfaga. La cola filtrada tiene una constante interna de 105 ms y responde también a AmpDec y AmpRel.

| Tone | Primera | Segunda | Tercera | Cuarta |
|---|---|---|---|---|
| 0 | 0 ms | 10 ms | 21 ms | 34 ms |
| 0,50 | 0 ms | 16 ms | 33,6 ms | 54,4 ms |
| 1 | 0 ms | 22 ms | 46,2 ms | 74,8 ms |

## Comprobaciones

Dos compilaciones ARM64 idénticas. En QEMU se probaron 44,1 y 48 kHz con velocidad 108, las tres posiciones de Tone de la tabla y AmpDec y AmpRel juntos al mínimo y al máximo. En los doce casos R1 conservó las cuatro ráfagas y las primeras 400 muestras fueron idénticas entre ajustes a cada frecuencia. Al mínimo, en el original solo se detectó la primera. En R1, con tiempos mínimos, la cuarta quedó entre −1,07 y +0,60 dB respecto a la primera.

En [el registro de medidas](drumsynth-clap-resultados.txt), GROUP distingue el original (v0), R1 (v1) y una simulación sobre la salida de R1 con dos reflexiones a 13 y 23 ms (v2). Se eligió la cola sin reflexiones para preservar la separación en posiciones medias y abiertas. Para cada inicio previsto, la prueba busca la mayor potencia media en ventanas de 2 ms que empiezan entre 0 y 6 ms después. Cuenta el golpe si supera el doble de la potencia de los 2 ms anteriores y el 1 % del primer máximo. El contraste se muestra hasta 100 dB. Es una medida de señal y no una prueba auditiva.

Se comprobó la igualdad de los canales de síntesis, el paso de entrada estéreo, la continuidad al dividir bloques y el redisparo. El evento de la muestra 79 produjo audio en la 80 tras el filtro. Una copia instrumentada superó la prueba de fallo de reserva, reintento y liberación de memoria. Quedan pendientes la escucha, el panel y el consumo de CPU en la S2400.

Código base [TTplugs/drumsynth](https://github.com/TTplugs/drumsynth/tree/8e54e114b7bd8e07b05164d91c87f53394904d63).
