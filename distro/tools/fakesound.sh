#!/usr/bin/env bash
# Fake sound for the quick settings in scripts/desktop.sh: a PipeWire of its own with virtual outputs
# and microphones, one of which hears a tone. Only inside sandbox.sh, which sees neither the sound card
# nor the user's PipeWire.
set -euo pipefail
[[ -n "${PLASMACENTER_SANDBOX:-}" ]] || { echo "Only inside scripts/sandbox.sh" >&2; exit 1; }

for daemon in pipewire wireplumber pipewire-pulse; do
  "${daemon}" >/dev/null 2>&1 &
done
for _ in {1..50}; do pactl info >/dev/null 2>&1 && break; sleep 0.1; done

# One-word names: pactl cuts them at the first space.
device() { pactl load-module "$1" "${@:2}" >/dev/null; }
device module-null-sink sink_name=speakers sink_properties='node.nick=Speakers'
device module-null-sink sink_name=headphones sink_properties='node.nick=Headphones device.form_factor=headphone'
device module-null-sink sink_name=tone sink_properties='node.nick=Tone'
device module-null-sink media.class=Audio/Source/Virtual sink_name=camera channel_map=mono sink_properties='node.nick=Camera'
device module-remap-source master=tone.monitor source_name=microphone source_properties='node.nick=Microphone'
pactl set-default-sink speakers
pactl set-default-source camera

python3 -I - <<'P' >/tmp/tone.wav
import math, struct, sys, wave
with wave.open(sys.stdout.buffer, "wb") as out:
    out.setparams((1, 2, 48000, 0, "NONE", ""))
    out.writeframes(b"".join(struct.pack("<h", int(16000 * math.sin(i * 0.0576))) for i in range(48000 * 60)))
P
paplay --device=tone /tmp/tone.wav >/dev/null 2>&1 &
echo ready
