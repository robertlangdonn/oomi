"""Serve an Oomi test release on a specific LAN address over HTTPS."""
import argparse
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
import re
import ssl
from urllib.parse import urlsplit


class ReleaseHandler(SimpleHTTPRequestHandler):
    def send_head(self):
        if not re.fullmatch(r"/(?:manifest\.(?:json|sig)|oomi-[1-9][0-9]*\.bin)",
                            urlsplit(self.path).path):
            self.send_error(404)
            return None
        return super().send_head()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--bind", required=True)
    parser.add_argument("--port", type=int, default=8443)
    parser.add_argument("--directory", required=True)
    parser.add_argument("--cert", required=True)
    parser.add_argument("--key", required=True)
    args = parser.parse_args()
    handler = partial(ReleaseHandler, directory=args.directory)
    with ThreadingHTTPServer((args.bind, args.port), handler) as server:
        tls = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        tls.minimum_version = ssl.TLSVersion.TLSv1_2
        tls.load_cert_chain(args.cert, args.key)
        server.socket = tls.wrap_socket(server.socket, server_side=True)
        print(f"Serving signed releases at https://{args.bind}:{args.port}", flush=True)
        server.serve_forever()
