#!/usr/bin/env python3
"""Fake session server, to try in scripts/desktop.sh what ends the session. It writes down what it is asked.

It does not start outside of the throwaway session of sandbox.sh: it would take the place of the real one.
"""

import os
import sys

import dbus
import dbus.mainloop.glib
import dbus.service
from gi.repository import GLib

if not os.environ.get("PLASMACENTER_SANDBOX"):
    sys.exit("Only inside scripts/sandbox.sh")


class Server(dbus.service.Object):
    NAME = "org.kde.KSMServerInterface"

    @dbus.service.method(NAME, out_signature="b")
    def closeSession(self):
        print("closeSession", flush=True)
        return True

    @dbus.service.method(NAME)
    def resetLogout(self):
        print("resetLogout", flush=True)


class Application(dbus.service.Object):
    @dbus.service.method("org.qtproject.Qt.QCoreApplication")
    def quit(self):
        print("quit", flush=True)


dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)
bus = dbus.SessionBus()
objects = [Server(bus, "/KSMServer"), Application(bus, "/MainApplication")]
name = dbus.service.BusName("org.kde.ksmserver", bus)
print("ready", flush=True)
GLib.MainLoop().run()
