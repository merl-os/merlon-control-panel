# Distribución

Todo lo que la distribución añade a una Fedora con Plasma para parecerse a Windows 11. Se instala
con paquetes RPM, que sirven igual para Fedora, para Kinoite y para una imagen propia.

## Paquetes

```sh
scripts/dev.sh rpm                       # los crea en build/rpm/RPMS y pasa las pruebas
scripts/rpmtest.sh <carpeta> --desktop   # los comprueba sin instalar nada en este equipo
scripts/kinoite.sh                       # los instala en la imagen de Kinoite; es lo que pasa la CI
```

| Paquete | Contenido |
| --- | --- |
| `plasmacenter` | La aplicación de ajustes |
| `plasmacenter-desktop` | Temas globales claro y oscuro: colores, iconos, estilo de Plasma, decoración de ventanas, barra de tareas, bandeja, menú Inicio, notificaciones, ajustes rápidos, fondos y pantalla de bienvenida |
| `selawik-fonts` | La fuente de la interfaz, con su licencia |
| `plasmacenter-defaults` | Convierte lo anterior en lo que ve cualquier cuenta nueva. Trae los demás y las fuentes de Fedora |

Con solo los tres primeros no cambia nada hasta elegir el tema en Personalización → Temas.
Con `plasmacenter-defaults` cambia de serie, también el fondo de las pantallas de bloqueo y de
inicio de sesión; lo que cada usuario haya elegido tiene prioridad.

En el `Containerfile` de la imagen:

```dockerfile
COPY build/rpm/RPMS/ /tmp/rpms/
RUN dnf install -y $(find /tmp/rpms -name '*.rpm' ! -name '*-debug*') && rm -rf /tmp/rpms
```

En una Kinoite ya instalada, `rpm-ostree install` con los mismos ficheros. Los paquetes no van
firmados y se compilan para la Fedora del devcontainer (45): la decoración usa una interfaz de
KDE que puede cambiar entre versiones de Plasma, y hay que recompilar con cada una. La bandeja usa
piezas internas de la de Plasma; si un día faltan, sale la de serie.

## De dónde sale cada cosa

| Carpeta | Qué es |
| --- | --- |
| `rootfs/` | Ficheros que se copian tal cual a `/usr` y `/etc` |
| `widgets/` | Piezas de QML que usan varios plasmoides; se copian en cada uno al instalar |
| `decoration/` | Decoración de ventanas (C++, KDecoration3) |
| `tray/` | Bandeja de la barra (C++ y QML sobre la de Plasma) |
| `icons/` | `icons.map` dice qué dibujo lleva cada nombre de KDE; `make.py` genera los dos temas al compilar |
| `tools/theme.py` | Genera los esquemas de color y el estilo de Plasma de `rootfs`. **No se editan a mano** |
| `tools/wallpaper.sh` | Genera los fondos (`scripts/dev.sh exec distro/tools/wallpaper.sh`) |
| `tools/previews.sh` | Rehace las vistas previas de los temas con las capturas de `desktop.sh` |
| `plasmacenter.spec` | Los paquetes |

Para añadir un icono: su línea en `icons/icons.map` y `icons/make.py --import <carpeta icons del
paquete @fluentui/svg-icons>`, que copia los dibujos que falten a `icons/fluent`. Los que Fluent no
tiene están en `icons/own`, y para el resto de nombres se usan los de Brisa.

## Comprobaciones

`scripts/dev.sh distro` deja en `build/distro-root` lo mismo que instalan los paquetes. Con eso,
en una sesión desechable y sin tocar el sistema:

- `scripts/distro.sh <carpeta>`: fuentes, suavizado, licencias y piezas de los temas.
- `scripts/desktop.sh <carpeta>`: captura el escritorio, el menú, las ventanas, las
  notificaciones, los ajustes rápidos y la bandeja en claro y oscuro. `tools/trayitems.py` pone las
  aplicaciones falsas que salen en ella.

## Barra de tareas

A la derecha van tres piezas, como en Windows 11:

- `org.plasmacenter.tray`: los iconos de otras aplicaciones y lo que no está en las otras dos. A la
  vista solo quedan los que elija el usuario, los que piden atención, y la cámara y el teclado cuando
  hacen falta. El resto está detrás de la flecha, con su nombre. En sus ajustes, o con el botón
  derecho en la flecha, «Mostrar todos los iconos» los saca todos.
- `org.plasmacenter.quicksettings`: red, sonido y batería en un botón. La rueda cambia el volumen
  y el botón central silencia.
- `org.plasmacenter.notifications`: reloj, avisos y calendario (`Meta+N`). Sustituye al de Plasma y
  usa sus mismos ajustes; con los dos en el panel, cada aviso saldría dos veces.

La plantilla `org.plasmacenter.taskbar` quita de la bandeja los de Plasma que sustituyen. Un panel
que ya existe no cambia al actualizar el paquete: hay que volver a aplicar el tema marcando también
la disposición del escritorio. Si solo falta la bandeja, `scripts/usetray.sh` la cambia sin mover
nada más, y con `--undo` vuelve la de Plasma.

### Tamaño de los iconos

Deben verse sin esfuerzo a cualquier escala, y pesar lo mismo unos que otros. En píxeles lógicos:

| Dónde | Caja | Dibujo |
| --- | --- | --- |
| Aplicaciones de la barra y botón Inicio | 32 | unos 27 |
| Bandeja, ajustes rápidos y campana | 20 | unos 16 |
| Fila de la aplicación de ajustes, con dos líneas de texto | 24 | unos 20 |
| Flechas y botones junto a un texto | 20 | unos 16 |

- `Kirigami.Icon` baja al tamaño de icono anterior (16, 22, 32…): una caja de 20 se dibuja a 16. Donde
  no se quiera, `roundToIconSize: false`.
- Cada aplicación dibuja el icono de su bandeja a su manera: unos llenan el lienzo y otros dejan la
  mitad vacía. `trayicons.cpp` mide lo que hay dibujado y ajusta la escala: más pequeño lo macizo, más
  grande lo que apenas ocupa.
- En la barra, el icono sube 1 px, porque la raya de debajo también pesa. Mide 52 px de alto, con 56 de
  un icono al siguiente: con 48, los que llenan su lienzo casi tocaban la raya y se veían apretados. A
  partir de 56 de alto, Plasma pasa a iconos de 48.
- Comprobarlo a varias escalas: `SANDBOX_SCALE` a 1, 1.25, 1.7 y 2.

Eso es lo de serie. Se cambia en Personalización → Barra de tareas:

| Ajuste | Valores | Qué guarda |
| --- | --- | --- |
| Tamaño de la barra | 38, **52** o 68 de alto | El alto del panel: Plasma pone los iconos a 22, 32 o 48 |
| Separación | 0, **1** o 3 | `iconSpacing` del gestor de tareas |
| Iconos junto al reloj | 16, **20** o 24 | `iconSize` de la bandeja, los ajustes rápidos y las notificaciones |
| Mostrar todos | **no** o sí | `showAllItems` de la bandeja |

Un widget nuevo con iconos junto al reloj debe tener también `iconSize` en su `main.xml`, y estar en la
lista `own` de `src/app/taskbar.cpp`.

## Marcas y licencias

- Los iconos son de Fluent System Icons, de Microsoft, con licencia MIT; su aviso va en cada copia
  (`icons/LICENSE`).
- El logotipo del botón Inicio, las carpetas y los fondos son dibujos propios. No se incluye nada
  de Windows que no sea libre (logotipo, fondos, sonidos, punteros) ni se usa su nombre.

## Fuentes

| Uso | Windows 11 | Aquí | Llega con | Licencia |
| --- | --- | --- | --- | --- |
| Interfaz | Segoe UI Variable, 14 px | Selawik, 10,5 pt (14 px) | paquete `selawik-fonts` | OFL 1.1 |
| Texto pequeño y título de ventana | 12 px | Selawik, 9 pt (12 px) | igual | OFL 1.1 |
| Ancho fijo | Cascadia Mono | Cascadia Mono | paquete de Fedora | OFL 1.1 |
| Lo que Selawik no tiene (griego, cirílico, ª, º, flechas…) | — | Noto Sans | paquete de Fedora | OFL 1.1 |

Selawik es de Microsoft, que la publicó como sustituta libre de Segoe UI. No tiene cursiva (se
inclina la redonda) ni ajuste de espacio entre pares de letras.

Los documentos y páginas que piden Segoe UI o Consolas por su nombre reciben Selawik y Cascadia.

### Licencias

Solo se incluyen fuentes que se pueden redistribuir, y se cumple su licencia:

- Segoe UI y Consolas **no** se pueden incluir: su licencia las limita a Windows.
- Cada fuente va en su carpeta con su `LICENSE.txt` y el aviso de copyright, y sigue bajo su
  propia licencia, sea cual sea la del resto del repositorio.
- Selawik es un nombre reservado: los ficheros son los de la versión 1.01, sin tocar. Si algún
  día hay que modificarla (también convertirla de formato o recortarla), debe llamarse de otra
  forma y seguir siendo OFL.
- La OFL no permite vender las fuentes por separado, ni usar el nombre de Microsoft para
  promocionar una versión modificada.
- `<fuente>.sha256` guarda las sumas de los ficheros publicados; `scripts/distro.sh` falla si
  cambian o falta la licencia.

## Suavizado como ClearType

- `54-windows-like-fonts.conf`: subpíxeles RGB con filtro, y ajuste a la rejilla solo en
  vertical (`hintslight`). Se lee después de la configuración del usuario, que tiene prioridad.
- `text-rendering.sh`: con escala fraccionaria, KDE dibuja el texto de QML de otra forma y Qt lo
  deja en grises si la pantalla no dice cómo son sus subpíxeles. La variable lo corrige, y solo
  se pone si en «Fuentes» están elegidos los subpíxeles RGB (se nota al volver a entrar).
- `30-text-rendering`: KDE pasa a GTK el nombre de la fuente, pero no el suavizado. Este ajuste
  lo pone en las aplicaciones de GTK 3; no cambia al tocar «Fuentes».
- Las aplicaciones de GTK 4 dibujan siempre en grises: no admiten subpíxeles.
- En pantallas BGR, verticales u OLED con otra disposición hay que cambiarlo en «Fuentes».
