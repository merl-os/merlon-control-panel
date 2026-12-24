#!/usr/bin/env python3
"""Aplicaciones falsas en la bandeja, para verla con iconos de todo tipo en scripts/desktop.sh.

    trayitems.py            las abre todas, cada una en su proceso, hasta que se maten
    trayitems.py <nombre>   solo una
"""

import subprocess
import sys
import time

from PyQt6.QtCore import QPointF, QRectF, Qt, pyqtClassInfo, pyqtProperty
from PyQt6.QtDBus import QDBusAbstractAdaptor, QDBusConnection, QDBusMessage, QDBusObjectPath
from PyQt6.QtGui import QColor, QIcon, QPainter, QPen, QPixmap
from PyQt6.QtWidgets import QApplication, QSystemTrayIcon

# Llena todo el lienzo, como muchas; en línea y ancha; un medidor estrecho; diminuta en su
# lienzo; de color; y una que da un icono que no se encuentra, como Steam dentro de Flatpak.
NAMES = {"disco": "Mensajería", "nube": "Cortafuegos", "medidor": "Medidor de CPU", "diminuta": "Copias de seguridad", "color": "Música", "perdida": "org.kde.konsole"}


def drawn(name: str) -> QIcon:
    pixmap = QPixmap(64, 64)
    pixmap.fill(Qt.GlobalColor.transparent)
    p = QPainter(pixmap)
    p.setRenderHint(QPainter.RenderHint.Antialiasing)
    white = QColor("white")
    if name == "disco":
        p.setBrush(white)
        p.setPen(Qt.PenStyle.NoPen)
        p.drawEllipse(0, 0, 64, 64)
        p.setCompositionMode(QPainter.CompositionMode.CompositionMode_Clear)
        p.drawEllipse(18, 18, 28, 28)
    elif name == "nube":
        p.setPen(QPen(white, 5))
        p.drawRoundedRect(QRectF(3, 14, 58, 36), 18, 18)
        p.drawLine(QPointF(20, 32), QPointF(44, 32))
    elif name == "medidor":
        p.fillRect(QRectF(20, 10, 24, 44), QColor("#4cc2ff"))
    elif name == "diminuta":
        p.setPen(QPen(white, 3))
        p.drawRect(QRectF(22, 22, 20, 20))
    elif name == "color":
        p.setBrush(QColor("#1db954"))
        p.setPen(Qt.PenStyle.NoPen)
        p.drawRoundedRect(QRectF(6, 6, 52, 52), 12, 12)
        p.setPen(QPen(QColor("black"), 5))
        p.drawArc(QRectF(16, 20, 32, 26), 30 * 16, 120 * 16)
    p.end()
    return QIcon(pixmap)


@pyqtClassInfo("D-Bus Interface", "org.kde.StatusNotifierItem")
class Lost(QDBusAbstractAdaptor):
    """El icono que pide está en una carpeta que aquí no existe."""

    @pyqtProperty(str)
    def Id(self) -> str:
        return "org.kde.konsole"

    @pyqtProperty(str)
    def Title(self) -> str:
        return "Icono perdido"

    @pyqtProperty(str)
    def Status(self) -> str:
        return "Active"

    @pyqtProperty(str)
    def Category(self) -> str:
        return "ApplicationStatus"

    @pyqtProperty(str)
    def IconName(self) -> str:
        return "no_such_tray_mono"

    @pyqtProperty(str)
    def IconThemePath(self) -> str:
        return "/no/such/folder"

    @pyqtProperty(QDBusObjectPath)
    def Menu(self) -> QDBusObjectPath:
        return QDBusObjectPath("/NO_DBUSMENU")

    @pyqtProperty(bool)
    def ItemIsMenu(self) -> bool:
        return False


if len(sys.argv) < 2:
    children = [subprocess.Popen([sys.executable, "-I", __file__, name]) for name in NAMES]
    for child in children:
        child.wait()
    sys.exit()

name = sys.argv[1]
app = QApplication([name])
app.setApplicationName(name)
app.setQuitOnLastWindowClosed(False)
if name == "perdida":
    adaptor = Lost(app)
    bus = QDBusConnection.sessionBus()
    # Quien los reúne puede arrancar después; las demás ya esperan por su cuenta.
    for _ in range(100):
        if bus.interface().isServiceRegistered("org.kde.StatusNotifierWatcher").value():
            break
        time.sleep(0.1)
    bus.registerObject("/StatusNotifierItem", app, QDBusConnection.RegisterOption.ExportAdaptors)
    call = QDBusMessage.createMethodCall("org.kde.StatusNotifierWatcher", "/StatusNotifierWatcher", "org.kde.StatusNotifierWatcher", "RegisterStatusNotifierItem")
    call.setArguments(["/StatusNotifierItem"])
    reply = bus.call(call)
    if reply.type() == QDBusMessage.MessageType.ErrorMessage:
        sys.exit(reply.errorMessage())
else:
    icon = QSystemTrayIcon(drawn(name))
    icon.setToolTip(NAMES[name])
    icon.show()
sys.exit(app.exec())
