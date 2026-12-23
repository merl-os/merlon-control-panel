# Valores de serie de la distribución

`rootfs/` contiene los ficheros que la distribución pone sobre una Fedora con Plasma. No los usa
la aplicación ni los instala `scripts/dev.sh install`. En el `Containerfile` de la imagen:

```dockerfile
RUN dnf install -y cascadia-mono-fonts google-noto-sans-vf-fonts google-noto-sans-mono-vf-fonts google-noto-color-emoji-fonts
COPY distro/rootfs/ /
RUN dconf update
```

`scripts/distro.sh <carpeta>` los prueba en una sesión desechable, sin tocar el sistema.

## Fuentes

| Uso | Windows 11 | Aquí | Llega con | Licencia |
| --- | --- | --- | --- | --- |
| Interfaz | Segoe UI Variable, 14 px | Selawik, 10,5 pt (14 px) | `rootfs/usr/share/fonts/selawik` | OFL 1.1 |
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
