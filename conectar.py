"""Preparar la LAN y cargar TelliMQTT desde la raíz del proyecto."""
import argparse
import getpass
import ipaddress
import json
from pathlib import Path
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parent
SERVER = ROOT / "servidor"
BOARD = "esp32:esp32:esp32"
PORT = "/dev/ttyUSB0"


def configurar(ip, red, clave, token):
    valores = dict(RED=red, CLAVE=clave, URI=f"mqtt://{ip}:1883", TOKEN=token)
    return "".join(f'constexpr char {k}[] = {json.dumps(v, ensure_ascii=False)};\n'
                   for k, v in valores.items())


def ip_local():
    interfaces = json.loads(subprocess.check_output(["ip", "-j", "-4", "addr"]))
    redes = ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16")
    ips = {}
    for iface in interfaces:
        nombre = iface["ifname"]
        if nombre.startswith(("docker", "br-", "veth", "tun", "wg")):
            continue
        for addr in iface["addr_info"]:
            ip = addr["local"]
            if any(ipaddress.ip_address(ip) in ipaddress.ip_network(r) for r in redes):
                ips[ip] = nombre
    if not ips:
        raise SystemExit("No se encontró una IP privada en la LAN.")
    for ip, nombre in ips.items():
        print(nombre, ip)
    propuesta = next(iter(ips)) if len(ips) == 1 else ""
    ip = input(f"IP LAN de este PC [{propuesta}]: ").strip() or propuesta
    if ip not in ips:
        raise SystemExit("Selecciona una IP de la lista.")
    return ip


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--broker", type=ipaddress.IPv4Address,
                        help="IP privada de un broker existente. Omite Docker local.")
    args = parser.parse_args()
    if args.broker and not any(args.broker in ipaddress.ip_network(r)
                               for r in ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16")):
        parser.error("Usa una IP privada de la LAN.")
    if not Path(PORT).exists():
        raise SystemExit(f"No aparece {PORT}. Comprueba el USB.")
    token = (SERVER / "secrets/esp32").read_text().strip()
    ip = str(args.broker) if args.broker else ip_local()
    red = input("Nombre exacto del WiFi de 2.4 GHz: ")
    clave = getpass.getpass("Clave WiFi: ")
    if not red or not clave or not token:
        raise SystemExit("Faltan credenciales.")
    print(f"Se usará MQTT sin cifrado en {ip}:1883 y se reemplazará el programa de {PORT}.")
    if input("Solo en una LAN de confianza. Escribe SI para continuar: ") != "SI":
        return
    with tempfile.TemporaryDirectory() as tmp:
        sketch = Path(tmp) / "TelliMQTT"
        sketch.mkdir()
        shutil.copy(ROOT / "TelliMQTT/TelliMQTT.ino", sketch)
        (sketch / "config.h").write_text(configurar(ip, red, clave, token))
        build = Path(tmp) / "build"
        subprocess.run(["arduino-cli", "compile", "-j", "4", "-b", BOARD,
                        "--build-path", build, sketch], check=True)
        if not args.broker:
            env = SERVER / ".env"
            lines = env.read_text().splitlines() if env.exists() else []
            lines = [line for line in lines if not line.strip().startswith("MQTT_BIND=")]
            env.write_text("\n".join(lines + [f"MQTT_BIND={ip}"]) + "\n")
            subprocess.run(["docker", "compose", "up", "-d", "--wait", "--wait-timeout", "90"],
                           cwd=SERVER, check=True)
        subprocess.run(["arduino-cli", "upload", "-p", PORT, "-b", BOARD,
                        "--build-path", build, sketch], check=True)
    subprocess.run(["arduino-cli", "monitor", "-p", PORT, "--config", "baudrate=115200"],
                   check=True)


if __name__ == "__main__":
    main()
