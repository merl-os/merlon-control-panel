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

`scripts/dev.sh` sin argumentos muestra el resto de órdenes. La carpeta también se puede
abrir como devcontainer en el editor.

## Pendiente

- Ocultar módulos sin hardware asociado (`KCModuleData::isRelevant()`), p. ej. el panel
  táctil en un sobremesa.
- Página «Acerca de» con los módulos del Centro de información (`plasma/kcms/kinfocenter`).
- Empaquetado e instalación.
