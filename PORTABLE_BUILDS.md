# Builds para macOS y Linux

Esta configuración agrega builds portables sin editar `Source/` ni el proyecto de Visual Studio. El DSP, los parámetros y el diseño permanecen compartidos con la versión que ya funciona en REAPER.

Se necesita JUCE **9.0.6** en cada sistema, además del compilador nativo. El archivo de proyecto de Windows no se puede usar para compilar directamente en macOS o Linux; CMake genera los proyectos nativos para cada sistema.

## macOS

Instala Xcode o las Command Line Tools, CMake 3.22 o posterior y JUCE 9.0.6. Desde la carpeta del proyecto:

```sh
cmake -S . -B build -G Xcode -DJUCE_DIR="$HOME/JUCE"
cmake --build build --config Release --target CHUVE_DYNATONE_VST3 CHUVE_DYNATONE_AU CHUVE_DYNATONE_Standalone
bash packaging/macos/build-pkg.sh build
```

El paquete se genera en `dist/CHUVE-DYNATONE-macOS-unsigned.pkg`. Incluye VST3 para DAWs compatibles, AU para Logic Pro y la aplicación Standalone. El paquete no está firmado ni notarizado; para distribuirlo públicamente hace falta completar ese proceso con una cuenta Apple Developer.

## Linux

Instala CMake 3.22 o posterior, un compilador C++17 y las dependencias de desarrollo de JUCE para tu distribución (ALSA, GTK, X11 y FreeType). Desde la carpeta del proyecto:

```sh
cmake -S . -B build -DJUCE_DIR="$HOME/JUCE" -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target CHUVE_DYNATONE_VST3 CHUVE_DYNATONE_Standalone -j
bash packaging/linux/build-tarball.sh build
```

El paquete `dist/CHUVE-DYNATONE-Linux-VST3.tar.gz` contiene el VST3 y `install.sh`. Al ejecutarlo, el plugin se instala para el usuario actual en `~/.vst3`; la versión previa, si existe, se conserva con el sufijo `.backup.<fecha>`.

## Importante

Los paquetes macOS y Linux deben compilarse en sus respectivos sistemas. Esta PC con Windows no puede producir ni verificar esos binarios nativos. Esta configuración tampoco compila AAX; la exportación AAX de Windows permanece en el proyecto existente.
