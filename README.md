# drumsynth · LV2 para S2400

Seis instrumentos independientes. La compilación S2400 selecciona una voz por biblioteca con `DRUMSYNTH_SINGLE_INDEX`. La compilación sin ese selector conserva el motor conjunto anterior.

## Cambios de R1

| Plugin y guía de escucha | Cambio principal |
| --- | --- |
| [drumsynth-kick](docs/drumsynth-kick.md) | Tone controla el barrido inicial de hasta 36 semitonos. Su caída es independiente de la envolvente de volumen. |
| [drumsynth-snare](docs/drumsynth-snare.md) | Dos resonancias de distinta duración modelan el cuerpo de la caja y se combinan con el ruido del bordón. |
| [drumsynth-hihat](docs/drumsynth-hihat.md) | Dos bandas resonantes de ruido con excitaciones independientes definen el brillo y el cuerpo del charles. |
| [drumsynth-tom](docs/drumsynth-tom.md) | Las resonancias a 1,59 y 2,14 veces la fundamental decaen de forma independiente. |
| [drumsynth-clap](docs/drumsynth-clap.md) | Ráfagas de ruido con separación ajustada por Tone y una cola independiente. |
| [drumsynth-sub808](docs/drumsynth-sub808.md) | El deslizamiento sigue la última tecla pulsada y distingue las notas de cada canal MIDI. |

> Con tiempos cortos, Clap reproduce ahora el grupo entero y puede sonar más fuerte que antes.

## Compilación e instalación

En Linux con GNU Make y los compiladores cruzados `aarch64-linux-gnu-g++` y `aarch64-linux-gnu-gcc`, ejecuta desde la raíz del repositorio

```sh
make -j1 arm64-s2400
```

Busca las carpetas `.lv2` en `s2400-lv2/`. Copia al directorio de plugins de la tarjeta la carpeta de cada plugin que quieras probar con su biblioteca `.so`, `manifest.ttl` y el otro archivo `.ttl`. Guarda la versión anterior fuera de la ruta de búsqueda para evitar duplicar la URI. Vuelve a escanear los plugins y empieza con el volumen bajo.

## Comprobaciones

Los binarios ARM64 de R1 se probaron en QEMU a 44,1 y 48 kHz. Las guías recogen los ajustes de escucha y las mediciones. Queda por comprobar el panel, el sonido y el consumo de CPU en la S2400 física.

## License

GPL-2.0-only.

[README de la versión anterior](https://github.com/TTplugs/drumsynth/blob/8e54e114b7bd8e07b05164d91c87f53394904d63/README.md)
