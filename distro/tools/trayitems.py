#!/usr/bin/env python3
"""Fake apps in the tray, to see it with all sorts of icons in scripts/desktop.sh.

    trayitems.py            opens them all, each in its own process, until they are killed
    trayitems.py <name>     only one
"""

import subprocess
import sys
import time

from PyQt6.QtCore import QPointF, QRectF, Qt, pyqtClassInfo, pyqtProperty
from PyQt6.QtDBus import QDBusAbstractAdaptor, QDBusConnection, QDBusMessage, QDBusObjectPath
from PyQt6.QtGui import QColor, QIcon, QPainter, QPen, QPixmap
from PyQt6.QtWidgets import QApplication, QSystemTrayIcon

# One that fills the whole canvas, as many do; a wide outline; a narrow meter; one tiny in its
# canvas; one in colour; and one that gives an icon that cannot be found, like Steam inside Flatpak.
NAMES = {"disc": "Messaging", "cloud": "Firewall", "meter": "CPU meter", "tiny": "Backups", "color": "Music", "lost": "org.kde.konsole"}


def drawn(name: str) -> QIcon:
    pixmap = QPixmap(64, 64)
    pixmap.fill(Qt.GlobalColor.transparent)
    p = QPainter(pixmap)
    p.setRenderHint(QPainter.RenderHint.Antialiasing)
    white = QColor("white")
    if name == "disc":
        p.setBrush(white)
        p.setPen(Qt.PenStyle.NoPen)
        p.drawEllipse(0, 0, 64, 64)
        p.setCompositionMode(QPainter.CompositionMode.CompositionMode_Clear)
        p.drawEllipse(18, 18, 28, 28)
    elif name == "cloud":
        p.setPen(QPen(white, 5))
        p.drawRoundedRect(QRectF(3, 14, 58, 36), 18, 18)
        p.drawLine(QPointF(20, 32), QPointF(44, 32))
    elif name == "meter":
        p.fillRect(QRectF(20, 10, 24, 44), QColor("#4cc2ff"))
    elif name == "tiny":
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
    """The icon it asks for is in a folder that does not exist here."""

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
if name == "lost":
    adaptor = Lost(app)
    bus = QDBusConnection.sessionBus()
    # Whoever gathers them may start later; the others already wait by themselves.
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
