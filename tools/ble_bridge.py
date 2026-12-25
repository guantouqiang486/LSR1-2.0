#!/usr/bin/env python3
"""LSR1 Bluetooth LE -> UDP bridge.

Scans for the LSR1 BLE device, subscribes to its Nordic UART Service TX
notifications (the same "L0xxxx\\r\\n" lines as USB serial), and forwards each
line as a UDP datagram to BusDriver's "Udp" Values source.

Quick start (Windows / Linux / macOS with a BLE adapter):
    python -m pip install -r requirements.txt
    python tools/ble_bridge.py
    # In BusDriver: Values source = Udp, Port = 8889, click Start Udp.

The device BLE output is on by default and can be toggled in Web Hub.
"""
from __future__ import annotations

import argparse
import asyncio
import re
import socket
import sys
import time

DEVICE_NAME = "LSR1"
TX_CHARACTERISTIC_UUID = "6e400003-b5a3-f393-e0a9-e50e24dcca9e"
TCode_RE = re.compile(rb"L0\d{4}")


def parse_args() -> argparse.Namespace:
    p = argparse.ArgumentParser(description="LSR1 BLE NUS TCode -> UDP bridge")
    p.add_argument("--name", default=DEVICE_NAME, help="BLE advertised name (default: LSR1)")
    p.add_argument("--udp-host", default="127.0.0.1",
                   help="BusDriver UDP host (default: 127.0.0.1)")
    p.add_argument("--udp-port", type=int, default=8889,
                   help="BusDriver UDP port (default: 8889)")
    p.add_argument("--scan-timeout", type=float, default=8.0,
                   help="BLE scan duration in seconds (default: 8)")
    p.add_argument("--verbose", action="store_true", help="Print every TCode line")
    return p.parse_args()


async def find_device(name: str, timeout: float):
    from bleak import BleakScanner

    devices = await BleakScanner.discover(timeout=timeout)
    wanted = name.strip().lower()
    return next((d for d in devices if (d.name or "").strip().lower() == wanted), None)


async def run(args: argparse.Namespace) -> None:
    try:
        from bleak import BleakClient
        from bleak.exc import BleakError
    except ImportError as exc:
        raise SystemExit(
            "bleak is not installed. Run: python -m pip install -r requirements.txt"
        ) from exc

    udp = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    print(f"BLE bridge: looking for '{args.name}', output UDP -> "
          f"{args.udp_host}:{args.udp_port}", flush=True)
    try:
        while True:
            device = await find_device(args.name, args.scan_timeout)
            if device is None:
                print(f"  not found; retrying in 2 s (is the device powered and BLE enabled?)",
                      flush=True)
                await asyncio.sleep(2)
                continue

            disconnected = asyncio.Event()
            frames = 0
            pending = bytearray()
            last_note = time.monotonic()

            def on_disconnect(_client) -> None:
                disconnected.set()

            def on_notify(_sender, data: bytearray) -> None:
                nonlocal frames, last_note
                pending.extend(data)
                while True:
                    nl = pending.find(b"\n")
                    if nl < 0:
                        break
                    line = bytes(pending[:nl]).strip()
                    del pending[:nl + 1]
                    if not TCode_RE.fullmatch(line):
                        continue
                    payload = line + b"\r\n"
                    try:
                        udp.sendto(payload, (args.udp_host, args.udp_port))
                    except OSError as exc:
                        print(f"  UDP send failed: {exc}", flush=True)
                        continue
                    frames += 1
                    now = time.monotonic()
                    if args.verbose or frames == 1 or now - last_note >= 3.0:
                        print(f"  {payload.rstrip().decode()} -> UDP "
                              f"({frames} frames forwarded)", flush=True)
                        last_note = now

            print(f"  found {device.address}; connecting...", flush=True)
            try:
                async with BleakClient(device, disconnected_callback=on_disconnect,
                                       timeout=15.0) as client:
                    service = client.services.get_characteristic(TX_CHARACTERISTIC_UUID)
                    if service is None:
                        raise RuntimeError("Nordic UART TX characteristic not found")
                    await client.start_notify(service, on_notify)
                    print("  connected; subscribed to NUS TX. Ctrl+C to stop.", flush=True)
                    while client.is_connected and not disconnected.is_set():
                        await asyncio.sleep(0.25)
                    if not disconnected.is_set():
                        disconnected.set()
                    print(f"  disconnected after forwarding {frames} frames; rescanning...",
                          flush=True)
            except (BleakError, OSError, RuntimeError) as exc:
                print(f"  BLE error: {exc}; retrying...", flush=True)
            await asyncio.sleep(2)
    finally:
        udp.close()


def main() -> None:
    args = parse_args()
    try:
        asyncio.run(run(args))
    except KeyboardInterrupt:
        print("\nstopped")
        sys.exit(0)


if __name__ == "__main__":
    main()
