#!/usr/bin/env python3
"""Fake Bluetooth, power modes and logind, to try the quick settings and the screen of Ctrl+Alt+Del in
scripts/desktop.sh.

It plays BlueZ and logind on the system bus and PowerDevil on the session one, which are throwaway ones
in sandbox.sh. It does not start anywhere else: it would take the place of the real ones.
"""

import os
import sys

import dbus
import dbus.mainloop.glib
import dbus.service
from gi.repository import GLib

if not os.environ.get("PLASMACENTER_SANDBOX"):
    sys.exit("Only inside scripts/sandbox.sh")

PROPERTIES = "org.freedesktop.DBus.Properties"
ADAPTER, DEVICE, BATTERY = "org.bluez.Adapter1", "org.bluez.Device1", "org.bluez.Battery1"
HCI = "/org/bluez/hci0"
AUDIO, INPUT = "0000110b-0000-1000-8000-00805f9b34fb", "00001124-0000-1000-8000-00805f9b34fb"


class Thing(dbus.service.Object):
    def __init__(self, bus, path, interfaces):
        super().__init__(bus, path)
        self.interfaces = interfaces

    def change(self, interface, **values):
        self.interfaces[interface].update(values)
        self.PropertiesChanged(interface, dbus.Dictionary(values, signature="sv"), [])

    @dbus.service.signal(PROPERTIES, signature="sa{sv}as")
    def PropertiesChanged(self, interface, changed, invalidated):
        pass

    @dbus.service.method(PROPERTIES, in_signature="ss", out_signature="v")
    def Get(self, interface, name):
        return self.interfaces[interface][name]

    @dbus.service.method(PROPERTIES, in_signature="s", out_signature="a{sv}")
    def GetAll(self, interface):
        return self.interfaces[interface]

    @dbus.service.method(PROPERTIES, in_signature="ssv")
    def Set(self, interface, name, value):
        self.change(interface, **{name: value})


class Adapter(Thing):
    """When it goes off, everything disconnects; when it comes on, the headphones return by themselves."""

    devices = ()

    @dbus.service.method(PROPERTIES, in_signature="ssv")
    def Set(self, interface, name, value):
        self.change(interface, **{name: value})
        if name != "Powered":
            return
        for device in self.devices:
            if not value:
                device.change(DEVICE, Connected=False)
            elif BATTERY in device.interfaces:
                GLib.timeout_add(500, lambda it=device: it.change(DEVICE, Connected=True))


class Device(Thing):
    """The keyboard never answers, as if it were off."""

    @dbus.service.method(DEVICE, async_callbacks=("done", "failed"))
    def Connect(self, done, failed):
        def answer():
            if self.interfaces[DEVICE]["Icon"] == "input-keyboard":
                failed(dbus.DBusException("Host is down", name="org.bluez.Error.Failed"))
            else:
                self.change(DEVICE, Connected=True)
                done()

        GLib.timeout_add(1500, answer)

    @dbus.service.method(DEVICE)
    def Disconnect(self):
        self.change(DEVICE, Connected=False)


class Bluez(dbus.service.Object):
    def __init__(self, bus):
        super().__init__(bus, "/")
        adapter = {
            "Address": "00:00:00:00:00:01", "Name": "computer", "Alias": "computer", "Class": dbus.UInt32(0), "Powered": False, "Discoverable": False,
            "DiscoverableTimeout": dbus.UInt32(180), "Pairable": True, "PairableTimeout": dbus.UInt32(0), "Discovering": False,
            "UUIDs": dbus.Array([], signature="s"), "Modalias": "",
        }
        # Without these two, even if empty, the KDE library takes BlueZ for broken.
        manager = Thing(bus, "/org/bluez", {f"org.bluez.{name}1": dbus.Dictionary(signature="sv") for name in ("AgentManager", "ProfileManager")})
        self.things = {"/org/bluez": manager, HCI: Adapter(bus, HCI, {ADAPTER: adapter})}
        self.add(bus, 2, "Headphones", "audio-headset", 0x240404, AUDIO, battery=80)
        self.add(bus, 3, "Mouse", "input-mouse", 0x2580, INPUT)
        self.add(bus, 4, "Keyboard", "input-keyboard", 0x2540, INPUT)
        # In range, but not paired: it must not be in the list.
        self.add(bus, 5, "TV next door", "audio-card", 0x240414, AUDIO, paired=False)
        self.things[HCI].devices = [thing for thing in self.things.values() if isinstance(thing, Device)]

    def add(self, bus, number, name, icon, kind, service, paired=True, battery=None):
        path = f"{HCI}/dev_00_00_00_00_00_0{number}"
        interfaces = {DEVICE: {
            "Address": f"00:00:00:00:00:0{number}", "Name": name, "Alias": name, "Class": dbus.UInt32(kind), "Icon": icon, "Paired": paired,
            "Trusted": paired, "Blocked": False, "LegacyPairing": False, "Connected": False, "UUIDs": dbus.Array([service], signature="s"),
            "Modalias": "", "Adapter": dbus.ObjectPath(HCI),
        }}
        if battery:
            interfaces[BATTERY] = {"Percentage": dbus.Byte(battery)}
        self.things[path] = Device(bus, path, interfaces)

    @dbus.service.method("org.freedesktop.DBus.ObjectManager", out_signature="a{oa{sa{sv}}}")
    def GetManagedObjects(self):
        return {path: thing.interfaces for path, thing in self.things.items()}


class Logind(Thing):
    """Only says what the computer can do: it has nothing to turn it off with."""

    NAME = "org.freedesktop.login1.Manager"

    def __init__(self, bus):
        super().__init__(bus, "/org/freedesktop/login1", {self.NAME: {
            "RebootToFirmwareSetup": False, "RebootToBootLoaderMenu": dbus.UInt64(2**64 - 1), "RebootToBootLoaderEntry": "",
        }})

    @dbus.service.method(NAME, out_signature="s")
    def CanPowerOff(self):
        return "yes"

    @dbus.service.method(NAME, out_signature="s")
    def CanReboot(self):
        return "yes"

    @dbus.service.method(NAME, out_signature="s")
    def CanSuspend(self):
        return "yes"

    @dbus.service.method(NAME, out_signature="s")
    def CanHibernate(self):
        return "na"

    @dbus.service.method(NAME, out_signature="s")
    def CanHybridSleep(self):
        return "na"

    @dbus.service.method(NAME, out_signature="s")
    def CanSuspendThenHibernate(self):
        return "na"


class PowerDevil(dbus.service.Object):
    @dbus.service.method("org.kde.Solid.PowerManagement", in_signature="s", out_signature="b")
    def isActionSupported(self, action):
        return action == "PowerProfile"


class Profiles(dbus.service.Object):
    """As it is by default: with a mode in use, and none chosen in the settings."""

    NAME = "org.kde.Solid.PowerManagement.Actions.PowerProfile"
    current = "power-saver"

    @dbus.service.method(NAME, out_signature="as")
    def profileChoices(self):
        return ["power-saver", "balanced", "performance"]

    @dbus.service.method(NAME, out_signature="s")
    def configuredProfile(self):
        return ""

    @dbus.service.method(NAME, out_signature="s")
    def currentProfile(self):
        return self.current

    @dbus.service.method(NAME, out_signature="s")
    def performanceInhibitedReason(self):
        return ""

    @dbus.service.method(NAME, out_signature="s")
    def performanceDegradedReason(self):
        return ""

    @dbus.service.method(NAME, out_signature="aa{sv}")
    def profileHolds(self):
        return dbus.Array([], signature="a{sv}")

    @dbus.service.method(NAME, in_signature="s")
    def setProfile(self, profile):
        self.current = profile
        self.currentProfileChanged(profile)

    @dbus.service.signal(NAME, signature="s")
    def currentProfileChanged(self, profile):
        pass


dbus.mainloop.glib.DBusGMainLoop(set_as_default=True)
system, session = dbus.SystemBus(), dbus.SessionBus()
objects = [Bluez(system), Logind(system), PowerDevil(session, "/org/kde/Solid/PowerManagement"), Profiles(session, "/org/kde/Solid/PowerManagement/Actions/PowerProfile")]
names = [
    dbus.service.BusName("org.bluez", system),
    dbus.service.BusName("org.freedesktop.UPower.PowerProfiles", system),
    dbus.service.BusName("org.freedesktop.login1", system),
    dbus.service.BusName("org.kde.Solid.PowerManagement", session),
]
print("ready", flush=True)
GLib.MainLoop().run()
