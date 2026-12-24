# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Qué es

Aplicación de ajustes para KDE Plasma 6 (C++20, Qt 6, KF6) que imita la Configuración de
Windows 11. Es una interfaz nueva sobre los módulos de Plasma (KCM) ya instalados: los
ajustes en sí no se reimplementan, pero sí se cambia cómo se dibujan (la «piel»).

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
scripts/gallery.sh <carpeta> [kcm_id|sección…]   # abre y captura páginas (sin argumentos, todas)
SANDBOX_COLORS=BreezeLight scripts/gallery.sh <carpeta>   # lo mismo con tema claro
scripts/realmodules.sh <carpeta>             # prueba los módulos instalados de verdad
scripts/dev.sh distro                        # deja en build/distro-root la aplicación y el tema
scripts/distro.sh <carpeta>                  # prueba fuentes y temas de build/distro-root
scripts/desktop.sh <carpeta>                 # captura el escritorio de la distribución
scripts/dev.sh rpm && scripts/rpmtest.sh <carpeta> --desktop   # paquetes y su comprobación
scripts/kinoite.sh                           # los instala en la imagen de Kinoite; es lo que pasa la CI
```

Tras un cambio en la piel o en `ModulePage`, pasar `test`, `gallery.sh` completo (deja hojas
`sheet-NN.png` para revisarlas a ojo) y `realmodules.sh`. Cada uno tarda menos de un minuto y
no dependen entre sí.

- El contenedor corre sin red; las dependencias nuevas van en `.devcontainer/Containerfile`.
  Su versión de Fedora debe coincidir con la del host.
- `gallery.sh` y `realmodules.sh` usan `sandbox.sh`: una sesión de Plasma desechable (KWin
  virtual, D-Bus propio, `$HOME` en memoria, sin red ni bus del sistema). **Todo lo que cambie
  ajustes se prueba ahí**, nunca en la sesión del usuario. Los módulos que dependen del bus del
  sistema (red, usuarios, sonido…) salen vacíos dentro; para verlos con datos está `shot`.
  Con `SANDBOX_DISTRO=1` lleva encima `build/distro-root` (hay que rehacerlo con `dev.sh distro`
  tras cada cambio) y `SANDBOX_THEME=dark` elige su tema oscuro.
- `realmodulestest` se salta solo fuera de `sandbox.sh`, también en `dev.sh test`.
- `shot` filtra los módulos solo para Wayland, porque usa la plataforma `offscreen`, y
  `kcm_kscreen` no ve ninguna pantalla.
- Qt manda los mensajes al journal si stderr no es una terminal. Para verlos en un script
  hace falta `QT_FORCE_STDERR_LOGGING=1` (`shot` ya lo pone).

## Arquitectura

- `src/core` (`plasmacenter_core`, sin interfaz):
  - `sections.cpp`: las secciones de la barra lateral y la tabla módulo → sección. **Aquí se
    recoloca un módulo**; el orden de la tabla es el de la pantalla. Los módulos que no
    están en ella caen en una sección según su categoría de Plasma, y `--list-modules` los
    marca como `[unclassified]`. Esa tabla lleva también el icono de cada módulo (un fichero de
    `src/app/icons`), y `s_names`, los que se llaman como en Windows y no como en Plasma.
    Una sección con `parent` no sale en la barra: es una tarjeta al final de su sección madre
    (`about` en Sistema, `files` en Aplicaciones). Las de `ownContent` llevan una página nuestra
    además de sus módulos (`update`, `taskbar`).
  - `ModuleCatalog`: descubre los KCM en varias carpetas de plugins (Preferencias del sistema,
    Centro de información, Dolphin…), descarta los que no son para escritorio o para la
    plataforma actual, y busca. `HardwareWatcher` (en `src/app`) le dice después cuáles sobran
    porque no hay hardware; siguen pudiéndose abrir por su id.
  - `Navigator`: única fuente de verdad de la página visible (sección, módulo, historial,
    búsqueda). QML y ventana solo reaccionan a él. Su *leave guard* puede cancelar la salida
    de un módulo con cambios sin guardar.
  - `Updates`: la página «Actualización de software». Reúne varios `UpdateSource`, que llaman a los
    programas del sistema (`rpm-ostree`, `flatpak`, `fwupdmgr`) y leen su salida; `updatestest` los
    cambia por programas falsos en `PATH`. **Nunca probar `install()` en el host**: actualiza de verdad.
  - `HostName`: el nombre del equipo, que cambia `systemd-hostnamed` (polkit pide la contraseña).
    `hostnametest` usa uno falso en un D-Bus propio. **Nunca probar `rename()` en el host.**
- `TaskManager` (en `src/app`): los enlaces con el Administrador de tareas (`../merlon-taskmanager`), que se
  abre con direcciones `taskmanager:<página>`. Solo se ven si está instalado un `.desktop` que las
  atienda. Aquí está la tabla módulo → página.
- `Taskbar` (en `src/app`): la página Personalización → Barra de tareas. No guarda nada: manda un guion a
  `plasmashell` por D-Bus (`evaluateScript`), que cambia la barra al momento, y lee de él cómo ha
  quedado. `taskbartest` lo ejecuta contra paneles de mentira en un D-Bus propio.
- `src/skin` (`plasmacenter_skin`): el aspecto de Windows 11 dentro de los módulos.
- `src/app`: `MainWindow` es QtWidgets y contiene varias `QQuickWidget` (barra lateral y
  páginas) que comparten motor QML. No es QML puro porque parte de los KCM, como el de redes,
  son QtWidgets y no podrían ir incrustados. Los objetos de C++ llegan a QML como singletons
  de `org.plasmacenter.core` (`singletons.h`). Todo menos `main.cpp` va en la biblioteca
  `plasmacenter_ui`, para que las pruebas usen la misma interfaz que la aplicación.

### La piel

- `Skin` es un interceptor de URL del motor QML: cuando un módulo pide ciertos componentes de
  KDE (la tabla de `skin.cpp`) recibe los de `src/skin/*.qml`, que deben tener **la misma
  interfaz** que el original. Si aun así un módulo no carga, `ModulePage` lo reabre sin piel y
  avisa con «opens without the Windows 11 look»; `gallery.sh` lo cuenta como fallo.
- El fichero sustituido conserva la URL del original. Por eso los nuestros importan
  `org.plasmacenter.skin` de forma explícita, y llegan al original con la ruta absoluta
  `qrc:/qt/qml/org/plasmacenter/skin/original/…` (con su `qmldir`).
- El código del módulo ve los `id` de los componentes de KCMUtils que sustituimos: no usar
  ahí nombres corrientes como `root`.
- `SkinStyle` es un `QProxyStyle`: dibuja los controles de los módulos de QtWidgets y también
  los que el estilo de escritorio de KDE pinta con `QStyle` en los de QML.
- `FormCards` convierte en tarjetas los `QFormLayout` de los módulos de QtWidgets, también en
  los diálogos que abren otros módulos (complementos de KRunner, efectos, decoraciones).
- Los colores de `Kirigami.Theme` solo valen en elementos que estén en la escena: en un `Item`
  suelto, como los de un singleton, salen negros.
- Las casillas pálidas de algunas capturas de `gallery.sh` son el color de ventana inactiva de
  Plasma (hay muchas ventanas a la vez), no un fallo.
- `PLASMACENTER_NO_SKIN=1` desactiva todo lo anterior, para saber si un fallo es de la piel.

### ModulePage: lo delicado

Es lo único que escribe en la configuración del usuario; `modulepagetest` cubre estas reglas
con módulos falsos (`autotests/fakekcm`):

- Los cambios se aplican al instante, como en Windows, solo si el módulo es QML, lo admite y
  no necesita autorización. En los demás aparece «Aplicar».
- Abrir un módulo nunca guarda nada: algunos se marcan como modificados al cargar, así que
  solo cuentan los cambios posteriores a una interacción del usuario.
- `supportsInstantApply()` se consulta al `KQuickConfigModule` interior: el `KCModule` que lo
  envuelve devuelve siempre `true` (visto en KCMUtils 6.33).
- El tipo de módulo y los fallos de carga se reconocen por la clase que devuelve KCMUtils
  (`KCModuleQml`, `KCMError`), no por la carpeta del plugin.
- La ventana cierra el módulo en `closeEvent`, con el bucle de eventos aún vivo. Destruirlo
  después corrompía la memoria con `kcm_kwindecoration` (fallo intermitente al salir).
- Cada módulo recibe un `QWidget` contenedor propio y vacío, porque los KCM de QtWidgets
  instalan su layout directamente en el padre.
- `ModuleNavigation.qml` une las subpáginas de los módulos QML a nuestra navegación: quita su
  título y su flecha, y avisa a `Navigator` de cuáles hay abiertas. Depende de la estructura
  interna del envoltorio de KCMUtils (`pageStack`). Se retrocede siempre con `goBack()`: algunos
  módulos (usuarios, inicio automático) hacen algo al recibir ese aviso.

## Distribución

`distro/` es el escritorio de la distribución de Linux que llevará esta aplicación; la aplicación
no lo usa ni lo instala `dev.sh install`. Todo tiene que poder instalarse con los RPM de
`distro/plasmacenter.spec`: un fichero nuevo en `rootfs` se añade allí a la lista de su paquete, o
`rpmtest.sh` falla. Carpetas y generadores, en `distro/README.md`. A tener en cuenta:

- Los esquemas de color y el estilo de Plasma los escribe `tools/theme.py`, y los temas de iconos,
  `icons/make.py`: no se editan a mano.
- KPackage no sigue enlaces que salgan del paquete: lo común a los dos temas globales va en una
  plantilla de panel (`layout-templates/org.plasmacenter.taskbar`).
- El menú Inicio, los ajustes rápidos y las notificaciones son plasmoides con sus propios textos,
  traducidos en `po/es/plasma_applet_<id>.po`. Las piezas de QML comunes a los dos últimos están en
  `distro/widgets` y se copian al instalar. En ellos:
  - `Toasts.qml` (los avisos flotantes) es un singleton y no tiene el dominio de traducción del
    plasmoide: lo que se use ahí necesita `i18ndc()`.
  - KWin no mueve una ventana de aviso hasta que se vuelve a pintar; de ahí el `update()` tras
    colocarlas.
  - En un `Component` aparte, `prop: prop` se refiere a sí misma aunque haya un `id` con ese nombre.
  - Un aviso sin `desktop-entry` (el de `notify-send` a secas) no queda en la lista: es un ajuste de
    Plasma, no un fallo.
- No usar el `SortFilterProxyModel` de `QtQml.Models` con los modelos de la bandeja: tumba `plasmashell`
  (Qt 6.12.1) al abrir sus ajustes. Se ordena y se filtra en C++ (`traylist.cpp`, `trayfilter.cpp`).
- La bandeja (`distro/tray`) es la de Plasma con otra interfaz: su C++ no se puede usar desde un
  plasmoide de solo QML, así que `plugin.cpp` pide el objeto a la fábrica original con nuestros
  metadatos y Plasma busca el QML en nuestros recursos. Un programa de Flatpak, como Steam, puede dar
  la ruta de un icono que solo existe dentro de su caja: `TrayIcons` lo cambia por el de la aplicación.
- Tamaños de icono y peso visual, en `distro/README.md`. `Kirigami.Icon` redondea hacia abajo.
- La decoración es de KDecoration3, pero su grupo en `kwinrc` se sigue llamando
  `org.kde.kdecoration2`.
- Nada de marcas ni dibujos de Microsoft que no sean libres.

**No se incumple la licencia de ninguna fuente**: solo entran las que se pueden redistribuir, sin
modificar, con su `LICENSE.txt` y sus sumas en `distro/<fuente>.sha256`. Segoe UI no se puede
incluir.

## Convenciones

- Licencia GPL-3.0-or-later. Un fichero con partes de otro proyecto lleva en la cabecera los avisos
  del original, como los de `src/skin`.
- Código, comentarios y textos de origen en inglés; documentación y scripts en español.
- Todo texto visible pasa por `i18nc()` y se traduce en `po/es/plasmacenter.po`, que se
  mantiene a mano.
