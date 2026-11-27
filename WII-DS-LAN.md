# Experimental Wii–DS bridge for Android frontends

This ports the native Wii–DS radio bridge from ATEMVEGETA/melonDS beta.4,
including its Wi-Fi and NDS hooks, to the Android core. The bridge sources
retain their original copyright and licensing notices.

Frontends opt in per emulator instance with
`WiiDSBridge::ConfigureLAN(instance, enabled, diagnostics, peerIPv4)` and
call `Release(instance)` on destruction. The address is Dolphin's numeric
IPv4 address. Invalid or missing addresses while enabled fail closed.
The frontend must route its multiplayer platform calls to the bridge when
enabled and provide monotonic microsecond and millisecond clocks.

When enabled, the bridge receives UDP discovery on ports 7065–7080 and
restricts incoming packets to the configured Dolphin address and selected
source port. The companion Dolphin requires LAN support, such as
https://github.com/ATEMVEGETA/Dolphin/pull/1.

Normal multiplayer remains the frontend's backend when disabled. Frontends
should disable rewind during bridge operation. Settings apply when the
instance is created; do not mix normal multiplayer rooms with this mode.
Only use trusted local networks and copied game saves while testing.

The matching frontend is https://github.com/jetzeto/WatermelonDS.

## PocketWalker TCP IR

This core also ports the cartridge IR commands and transport from
ATEMVEGETA/melonDS-Connectivity at a0ebe9d82b346ac9e8654e8f25f78bac6fedd060,
with credits to Ceravia/melonDS-IR and DaveuRrr/melonDS. Original notices remain.
The Android SRAM pass-through and existing savestate byte layout are retained.

`PocketWalker::Configure(instance, enabled, port)` opens a nonblocking TCP
listener before the first guest IR poll. Reset closes the peer but retains
the listener; Release destroys the per-instance context. The matching frontend
provides Platform IR callbacks, persistent enable/port settings and disables
rewind while IR is active. The default port is 8081. Physical Pokewalker
hardware needs a separate IR adapter; this mode targets the PocketWalker emulator.

The early-connect regression failed before the startup fix and passed afterward.
Real socket tests on loopback and a PC LAN interface also cover byte exchange,
late connection, reset/reconnect, disabled mode and invalid ports. The tester
reported the fixed Android APK working with a remote peer. This is separate
from automated gameplay validation.
