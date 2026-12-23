# PlasmaCenter

Aplicación de ajustes para KDE Plasma 6 con el aspecto y la organización de la
Configuración de Windows 11. No reimplementa los ajustes: carga los mismos módulos
(KCM) que usa Preferencias del sistema.

## Desarrollo

Solo hace falta Podman. Se compila en un contenedor Fedora 45 sin acceso a `$HOME`,
D-Bus ni red, y el binario se ejecuta en el host contra las librerías de Plasma.

```sh
scripts/dev.sh run                 # compila y abre la aplicación
scripts/dev.sh run kcm_kscreen     # abre un módulo (o una sección: network)
scripts/dev.sh test                # compila y pasa las pruebas
```

`scripts/gallery.sh` y `scripts/realmodules.sh` abren los módulos instalados en una sesión de
Plasma desechable, sin tocar tu configuración. `scripts/dev.sh` sin argumentos muestra el resto
de órdenes. La carpeta también se puede abrir como devcontainer en el editor.

[`distro/`](distro/README.md) guarda lo que hará que la futura distribución de Linux se parezca a
Windows 11: tema claro y oscuro, iconos, menú Inicio, barra de tareas,
notificaciones, ajustes rápidos, ventanas, fondos y fuentes.
`scripts/dev.sh rpm` lo empaqueta todo, con la aplicación, en RPM.

## Instalación

```sh
scripts/dev.sh install             # solo para tu usuario, en ~/.local
scripts/dev.sh uninstall
```

Para todo el sistema, y con el tema de escritorio, están los [paquetes RPM](distro/README.md#paquetes).

## Qué incluye

- Todos los módulos de escritorio de Preferencias del sistema y del Centro de información,
  más los de Dolphin, la papelera y KRunner, en las secciones de Windows 11. Los de hardware
  que no está conectado se ocultan.
- Los ajustes de complementos de KRunner, efectos y decoraciones se abren desde la lista de su
  módulo, como en Plasma. Solo quedan fuera los módulos para móviles, los exclusivos de X11
  (en Wayland) y la portada de Preferencias del sistema.
- Nombres, descripciones e iconos (Fluent, licencia MIT) como los de Windows 11 en las páginas que
  también existen allí; la búsqueda sigue encontrando los nombres de Plasma.
- Tarjetas, interruptores y controles de Windows 11 también dentro de los módulos, con tema
  claro y oscuro.
- Actualizaciones del sistema (rpm-ostree) y de las aplicaciones (Flatpak) en una sola página, como
  Windows Update: buscar, instalar, reiniciar y qué versión hay instalada. El firmware se ofrece
  como opcional y se instala desde Discover.
- El nombre del equipo se cambia desde Inicio, Sistema o Acerca de, con la contraseña de un
  administrador.
- Los cambios se guardan al instante en los módulos que lo admiten; en el resto aparece
  «Aplicar».

## Pendiente

- La cuadrícula de fondos de pantalla conserva el fondo oscuro de Plasma.

## Licencia

[GPL-3.0-or-later](LICENSE), con estas excepciones, que siguen bajo la suya:

- Iconos de Fluent System Icons (`src/app/icons`, `distro/icons/fluent`): MIT, © Microsoft.
- Fuente Selawik (`distro/rootfs/usr/share/fonts/selawik`): OFL 1.1, © Microsoft.
- `.clang-format`: MIT, de KDE.

Los ficheros de `src/skin` que ocupan el lugar de componentes de KDE conservan partes de ellos; su
cabecera nombra a los autores originales.
