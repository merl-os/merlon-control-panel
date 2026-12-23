# shellcheck shell=sh

# With a fractional scale, KDE draws QML text from distance fields, and Qt does that in
# greyscale when the screen does not say how its subpixels are laid out, as most do not.
# Qt only knows the RGB layout here, so any other choice in the Fonts settings is left alone.
if [ -z "${QSG_DISTANCEFIELD_ANTIALIASING:-}" ] &&
   [ "$(kreadconfig6 --file kdeglobals --group General --key XftSubPixel)" = rgb ]; then
QSG_DISTANCEFIELD_ANTIALIASING=subpixel
export QSG_DISTANCEFIELD_ANTIALIASING
fi
