#!/usr/bin/env python3
"""Listen for LSR1 WiFi UDP TCode frames (diagnostic helper).

Use this to verify the WiFi UDP transport while BusDriver is not holding the
port. If Windows Firewall blocks the Python listener you may need to allow it
for the private/public network, or run BusDriver's Udp source directly.

    python tools/udp_probe.py
    python tools/udp_probe.py --port 8889 --seconds 10
"""
from __future__ import annotations

import argparse
import socket
import time


def main() -> None:
    p = argparse.ArgumentParser(description="Listen for LSR1 WiFi UDP TCode frames")
    p.add_argument("--host", default="0.0.0.0", help="Local bind address (default: all interfaces)")
    p.add_argument("--port", type=int, default=8889, help="UDP listen port (default: 8889)")
    p.add_argument("--seconds", type=float, default=0.0, help="Stop after N seconds; 0 = until Ctrl+C")
    args = p.parse_args()

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    sock.bind((args.host, args.port))
    sock.settimeout(0.5)
    print(f"listening for LSR1 UDP TCode on {args.host}:{args.port}  (Ctrl+C to stop)", flush=True)
    start = time.monotonic()
    count = 0
    last_report = start
    try:
        while True:
            if args.seconds and time.monotonic() - start >= args.seconds:
                break
            try:
                data, addr = sock.recvfrom(2048)
            except socket.timeout:
                continue
            count += 1
            now = time.monotonic()
            if count == 1 or now - last_report >= 2.0:
                text = data.decode("ascii", "replace").strip()
                print(f"{text}  from {addr[0]}  ({count} frames)", flush=True)
                last_report = now
    except KeyboardInterrupt:
        pass
    finally:
        sock.close()
        print(f"closed; received {count} frames", flush=True)


if __name__ == "__main__":
    main()
