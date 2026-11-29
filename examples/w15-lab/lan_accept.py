"""Run a coordinated WDS TLS and reconnect check from two machines on a private LAN."""

import argparse
import ipaddress
import json
from pathlib import Path
import platform
import secrets
import socket
import ssl
import time

from probe import Client, digest, server, templates, write
from tls_probe import credentials


PRIVATE_LAN = tuple(ipaddress.ip_network(network) for network in (
    "10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16",
))


def check(condition, message):
    if not condition:
        raise RuntimeError(message)


def trust(certificate):
    context = ssl.create_default_context(cafile=str(certificate))
    context.minimum_version = ssl.TLSVersion.TLSv1_2
    return context


def wait_for(client, condition):
    while not condition(client.latest):
        client.observe()
    return client.latest


def world_of(state, player_id):
    return next((player["world"] for player in state["players"] if player["id"] == player_id), None)


def machine():
    return {"os": platform.system(), "version": platform.version(), "device": digest(socket.gethostname())}


def host(args):
    address = ipaddress.IPv4Address(args.address)
    check(any(address in network for network in PRIVATE_LAN) or (args.loopback and address.is_loopback),
          "Use an IPv4 address assigned to the test host on the private LAN.")
    root = args.work.resolve()
    root.mkdir()
    guest = root / "guest"
    guest.mkdir()
    surface, cavern = templates(root)
    save = root / "campaign.json"
    cert, key = credentials(root, str(address))
    certificate = guest / "server.pem"
    certificate.write_bytes(cert.read_bytes())
    invitation = guest / "invitation.txt"
    token = secrets.token_hex(32)
    invitation.write_text(token + "\n", encoding="ascii")
    write(guest / "connection.json", {"host": str(address), "port": args.port,
                                    "machine": machine(), "loopback": args.loopback})
    settings = (str(args.port), "--bind", str(address), "--tls-cert", cert, "--tls-key", key,
                "--invite-file", invitation)
    context = trust(certificate)
    with server(args.server.resolve(strict=True), surface, cavern, save, *settings) as port:
        with Client(port, context=context, invite=token, address=str(address)) as local:
            local_id = local.latest["you"]
            local.connection.settimeout(args.wait)
            print(f"Host listening on {address}:{port}. Share only the guest files in {guest}", flush=True)
            joined = wait_for(local, lambda state: len(state["players"]) == 2)
            remote_id = next(player["id"] for player in joined["players"] if player["id"] != local_id)
            local.action("travel", world="cavern")
            final = wait_for(local, lambda state: world_of(state, remote_id) == "cavern")
            ticket = local.ticket
    restart_key = (final["revision"], final["world"], final["positions"], final["inventory"])
    original = save.read_bytes()
    with server(args.server.resolve(strict=True), surface, cavern, save, *settings, "--read-only"):
        with Client(args.port, ticket, context=context, address=str(address)) as local:
            state = local.latest
            check((state["revision"], state["world"], state["positions"], state["inventory"]) == restart_key,
                  "Host state changed on restart.")
            check(world_of(state, remote_id) == "cavern", "Guest world did not persist.")
        print("Server restarted in read-only mode. Press Enter after the guest reports success.", flush=True)
        input()
        check(save.read_bytes() == original, "The read-only server changed the campaign file.")
    write(root / "host-result.json", {"side": "host", "machine": machine(), "revision": final["revision"],
                                     "host_player": local_id, "guest_player": remote_id,
                                     "restarted_read_only": True, "loopback": args.loopback})
    print(f"Host result: {root / 'host-result.json'}", flush=True)


def join(args):
    root = args.guest.resolve(strict=True)
    settings = json.loads((root / "connection.json").read_bytes())
    context = trust(root / "server.pem")
    token = (root / "invitation.txt").read_text(encoding="ascii").strip()
    local_machine = machine()
    check(settings["loopback"] or local_machine["device"] != settings["machine"]["device"],
          "Start the guest on a second device.")
    port, address = settings["port"], settings["host"]
    with Client(port, context=context, invite=token, address=address) as guest:
        tls = guest.connection.version()
        different_network_address = guest.connection.getsockname()[0] != address
        check(settings["loopback"] or different_network_address, "The guest used the host's IP address.")
        guest_id = guest.latest["you"]
        guest.connection.settimeout(args.wait)
        joined = wait_for(guest, lambda state: len(state["players"]) == 2)
        host_id = next(player["id"] for player in joined["players"] if player["id"] != guest_id)
        wait_for(guest, lambda state: world_of(state, host_id) == "cavern")
        guest.action("travel", world="cavern")
        final = guest.latest
        ticket = guest.ticket
        print("Two clients reached the cavern. Waiting for the host to restart.", flush=True)
        try:
            guest.observe()
        except (EOFError, ConnectionResetError):
            pass
        else:
            raise RuntimeError("Unexpected update while waiting for restart.")
    deadline = time.monotonic() + 15
    while True:
        try:
            rejoined = Client(port, ticket, context=context, address=address)
            break
        except (ConnectionRefusedError, ConnectionResetError, EOFError):
            if time.monotonic() >= deadline:
                raise
            time.sleep(0.25)
    with rejoined:
        check(rejoined.latest == final, "Guest snapshot changed on reconnect.")
        rejoined.action("move", direction="east", expected="permission_denied")
        check(rejoined.query() == final, "Denied movement affected the snapshot.")
    output = root / "guest-result.json"
    write(output, {"side": "guest", "machine": local_machine, "revision": final["revision"],
                   "host_player": host_id, "guest_player": guest_id, "tls": tls,
                   "different_network_address": different_network_address,
                   "preserved_snapshot": True, "read_only_denied": True,
                   "loopback": settings["loopback"]})
    print(f"Guest success. Send only {output.name} to the host.", flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(required=True)
    hosting = commands.add_parser("host")
    hosting.add_argument("--server", required=True, type=Path)
    hosting.add_argument("--address", required=True)
    hosting.add_argument("--work", required=True, type=Path)
    hosting.add_argument("--port", type=int, default=47829, choices=range(1, 65536), metavar="PORT")
    hosting.add_argument("--wait", type=int, default=900)
    hosting.add_argument("--loopback", action="store_true", help="Allow a same-machine smoke check")
    hosting.set_defaults(run=host)
    joining = commands.add_parser("join")
    joining.add_argument("--guest", required=True, type=Path)
    joining.add_argument("--wait", type=int, default=120)
    joining.set_defaults(run=join)
    options = parser.parse_args()
    options.run(options)
