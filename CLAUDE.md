# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Qué es

Aplicación de ajustes para KDE Plasma 6 (C++20, Qt 6, KF6) que imita la Configuración de
Windows 11. Es una interfaz nueva sobre los módulos de Plasma (KCM) ya instalados: los
ajustes en sí no se reimplementan.

## Órdenes

El host es inmutable y no tiene compiladores: **todo se compila en el devcontainer** y no se
instala nada en el sistema. El binario se ejecuta en el host, porque los KCM, D-Bus y la
configuración del usuario están ahí.

```sh
scripts/dev.sh build
scripts/dev.sh test                          # compila + ctest
scripts/dev.sh test -R modulepagetest        # un solo binario de pruebas
scripts/dev.sh exec env QT_QPA_PLATFORM=offscreen ./build/bin/modulepagetest <función>
scripts/dev.sh shot /ruta/salida.png [kcm_id|sección]   # captura sin abrir ventana
scripts/dev.sh run --list-modules            # sección de cada módulo instalado
scripts/dev.sh exec bash -c 'clang-format -i $(find src autotests -name "*.cpp" -o -name "*.h")'
scripts/dev.sh image                         # rehace la imagen tras tocar el Containerfile
```

- El contenedor corre sin red; las dependencias nuevas van en `.devcontainer/Containerfile`.
  Su versión de Fedora debe coincidir con la del host.
- `shot` filtra los módulos solo para Wayland, porque usa la plataforma `offscreen`, y
  `kcm_kscreen` no ve ninguna pantalla.
- Qt manda los mensajes al journal si stderr no es una terminal. Para verlos en un script
  hace falta `QT_FORCE_STDERR_LOGGING=1` (`shot` ya lo pone).

## Arquitectura

- `src/core` (`plasmacenter_core`, sin interfaz):
  - `sections.cpp`: las secciones de la barra lateral y la tabla módulo → sección. **Aquí se
    recoloca un módulo**; el orden de la tabla es el de la pantalla. Los módulos que no
    están en ella caen en una sección según su categoría de Plasma, y `--list-modules` los
    marca como `[unclassified]`.
  - `ModuleCatalog`: descubre los KCM, descarta los que no son para escritorio o para la
    plataforma actual, y busca.
  - `Navigator`: única fuente de verdad de la página visible (sección, módulo, historial,
    búsqueda). QML y ventana solo reaccionan a él. Su *leave guard* puede cancelar la salida
    de un módulo con cambios sin guardar.
- `src/app`: `MainWindow` es QtWidgets y contiene varias `QQuickWidget` (barra lateral y
  páginas) que comparten motor QML. No es QML puro porque parte de los KCM, como el de redes,
  son QtWidgets y no podrían ir incrustados. Los objetos de C++ llegan a QML como singletons
  de `org.plasmacenter.core`, registrados en `main.cpp`.

### ModulePage: lo delicado

Es lo único que escribe en la configuración del usuario; `modulepagetest` cubre estas reglas
con módulos falsos (`autotests/fakekcm`):

- Los cambios se aplican al instante, como en Windows, solo si el módulo es QML, lo admite y
  no necesita autorización. En los demás aparece «Aplicar».
- Abrir un módulo nunca guarda nada: algunos se marcan como modificados al cargar, así que
  solo cuentan los cambios posteriores a una interacción del usuario.
- `supportsInstantApply()` se consulta al `KQuickConfigModule` interior: el `KCModule` que lo
  envuelve devuelve siempre `true` (visto en KCMUtils 6.33).
- Cada módulo recibe un `QWidget` contenedor propio y vacío, porque los KCM de QtWidgets
  instalan su layout directamente en el padre.
- El título repetido de los módulos QML se quita desde `HideModuleTitle.qml`, que depende de
  la estructura interna del envoltorio de KCMUtils (`pageStack`).

## Convenciones

- Código, comentarios y textos de origen en inglés; documentación y scripts en español.
- Todo texto visible pasa por `i18nc()` y se traduce en `po/es/plasmacenter.po`, que se
  mantiene a mano.
