#!/usr/bin/env python3
"""Receive ESP ERG Monitor WiFi log lines (UDP broadcast) and print them; optionally append to a file.

Usage: python3 tools/udp-log-listener.py [--port 4210] [--out log.txt]
"""
import argparse
import datetime
import socket

parser = argparse.ArgumentParser()
parser.add_argument("--port", type=int, default=4210)
parser.add_argument("--out")
args = parser.parse_args()

sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
sock.bind(("", args.port))
out = open(args.out, "a", buffering=1) if args.out else None
print(f"listening on udp/{args.port}", flush=True)
while True:
    data, (host, _) = sock.recvfrom(2048)
    line = f"{datetime.datetime.now():%H:%M:%S.%f}"[:-3] + f" {host} " + data.decode(errors="replace").rstrip("\n")
    print(line, flush=True)
    if out:
        out.write(line + "\n")
