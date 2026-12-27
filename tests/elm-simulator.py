"""Loopback ELM327 fixture for testing the OBD clear dialog on an emulator."""

import argparse
from pathlib import Path
import socket


def serve_connection(connection, scenario_file):
    previous = []
    moved = False
    cleared = False
    buffer = b""

    while chunk := connection.recv(4096):
        buffer += chunk
        while b"\r" in buffer:
            line, buffer = buffer.split(b"\r", 1)
            command = line.decode("ascii").strip()
            scenario = scenario_file.read_text(encoding="ascii").strip()
            snapshot_started = command == "03" and previous == ["010C", "010D"]
            previous = [*previous[-1:], command]

            if snapshot_started:
                print(f"snapshot: {scenario}", flush=True)
                if scenario == "move":
                    moved = True
                if scenario == "drop":
                    return
            if scenario != "move":
                moved = False

            driving = scenario == "drive"
            if command == "04":
                print(f"clear command: {scenario}", flush=True)
                response = {"refuse": "7F0422", "unknown": "NODATA"}.get(scenario, "44")
                cleared = response == "44"
            elif command == "03":
                response = "430000" if cleared else "430711"
                # ISO 9141: только заголовок вместо списка кодов при подготовке копии.
                if snapshot_started and scenario == "short":
                    response = "43"
            elif command == "0101":
                response = "410100000000" if cleared else "410181000000"
            elif command == "010D":
                response = "410D34" if driving else "410D14" if moved else "410D00"
            elif command.startswith("AT"):
                response = {"ATZ": "ELM327 v1.5", "ATDPN": "3", "ATDP": "ISO9141-2", "ATRV": "14.1V"}.get(command, "OK")
            else:
                response = {
                    "0100": "4100983B8000" if driving else "410080180000",
                    "0104": "41043D",
                    "0105": "410580",
                    "010C": "410C2170" if driving else "410C0CD0",  # 2140 / 820 rpm
                    "010F": "410F48",
                    "0110": "41100514",
                    "020200": "4202000711",
                    "020500": "42050082",
                    "07": "470000",
                }.get(command, "NODATA")
            connection.sendall(f"{response}\r>".encode("ascii"))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("scenario_file", type=Path, help="ASCII file containing drive, accept, move, drop, short, refuse or unknown")
    parser.add_argument("--port", type=int, default=35000)
    args = parser.parse_args()
    with socket.create_server(("127.0.0.1", args.port)) as listener:
        print(f"Listening on loopback:{args.port}", flush=True)
        while True:
            connection, _ = listener.accept()
            with connection:
                print("adapter connected", flush=True)
                try:
                    serve_connection(connection, args.scenario_file)
                except ConnectionError:
                    pass


if __name__ == "__main__":
    main()
