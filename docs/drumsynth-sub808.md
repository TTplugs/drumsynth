# drumsynth-sub808 · R1 para S2400

El deslizamiento sigue la última tecla pulsada y distingue las notas de cada canal MIDI.

[Compilación e instalación](../README.md) · [Mediciones R1](drumsynth-sub808-resultados.txt)

## Prueba de escucha

1. Pon Pitch y Oct a cero, AmpAtk a cero, AmpDec y AmpRel a 1, Tone a 0,25 y Glide a 0,25. Abre Cutoff y deja Drive, Reso, FEnv y Dist a cero.
2. Mantén la nota MIDI 45 (110 Hz) y pulsa la 57 (220 Hz) antes de soltar la primera. Escucha el deslizamiento sin un segundo ataque. Suelta la 57 mientras mantienes la 45 para comprobar el regreso. Repite en sentido inverso.
3. Deja un hueco entre notas o repite la misma tecla. Debe haber un ataque nuevo. Pon Glide a cero para disparar golpes individuales incluso si las notas se pisan.
4. Si el secuenciador solo envía Note On, dos alturas distintas durante una cola activa pueden interpretarse como legato. Usa Glide a cero para recuperar los ataques separados o programa Note Off antes de cada nuevo golpe. Comprueba este punto con tus patrones antiguos.

## Panel

| Página | A | B | C | D |
|---|---|---|---|---|
| 1 | Pitch | Oct | Tone | AmpAtk |
| 2 | AmpDec | AmpRel | FType | Cutoff |
| 3 | Reso | Drive | FEnv | FAtk |
| 4 | FDec | FRel | DType | Dist |
| 5 | Glide |  |  |  |

## Modelo

R1 da prioridad a la última tecla pulsada y distingue los 128 números de nota de cada uno de los 16 canales MIDI. Con Glide activo, una nota distinta solapada conserva la fase y la envolvente del golpe inicial, incluida su velocidad. La envolvente sigue decayendo. Al soltar la última tecla sin otra pulsada, la cola termina de forma natural. Se admite Note Off y Note On con velocidad cero. La repetición de una misma tecla en el mismo canal vuelve a disparar el sonido.

El recorrido es uniforme en semitonos. Su duración en milisegundos se fija al empezar el cambio y vale 3 + 1800 × Glide². Al poner Glide a cero, el oscilador pasa directamente a la frecuencia de destino. El original utilizaba esa escala como constante de tiempo de una aproximación exponencial en Hz, por lo que un ajuste guardado puede sentirse distinto.

## Comprobaciones

Dos compilaciones idénticas para ARM64 con GLIBC 2.17 y 2.27. En QEMU se midió el tiempo hasta la mitad musical de una octava entre 110 y 220 Hz con notas solapadas y Glide a 0,25.

| Frecuencia | Original al subir | Original al bajar | R1 al subir | R1 al bajar |
|---|---|---|---|---|
| 44,1 kHz | 61,79 ms | 101,84 ms | 57,78 ms | 57,76 ms |
| 48 kHz | 61,77 ms | 101,81 ms | 57,77 ms | 57,75 ms |

R1 alcanzó el destino en 115,5 ms con redondeo a muestras. En [el registro de medidas](drumsynth-sub808-resultados.txt), v0 es el original y v1 es R1. Las pruebas leen el estado del oscilador y la envolvente con la estructura de estas dos versiones. En legato el error de continuidad de fase fue inferior a 0,00001 radianes y la relación de amplitud de la envolvente entre muestras contiguas fue 0,99995. Se verificaron también el disparo en la muestra 79, la igualdad de audio al dividir el bloque, el retorno a la tecla anterior, los extremos MIDI, las notas repetidas y Glide a cero. La prueba de fallo de reserva, reintento y liberación de memoria empleó una copia instrumentada.

Quedan pendientes la escucha, el panel, el comportamiento del secuenciador y el consumo de CPU en la S2400.

Código base [TTplugs/drumsynth](https://github.com/TTplugs/drumsynth/tree/8e54e114b7bd8e07b05164d91c87f53394904d63).
