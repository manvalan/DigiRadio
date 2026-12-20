"""Serves OTA images and a scripted /next answer for the emulator probe."""
import http.server, sys, os, urllib.parse
SEQ = {"v1": ["v2"], "v2": ["bad", "none"], "bad": ["none"]}
calls = {}
class H(http.server.SimpleHTTPRequestHandler):
    def do_GET(self):
        u = urllib.parse.urlparse(self.path)
        if u.path == "/next":
            frm = urllib.parse.parse_qs(u.query).get("from", ["?"])[0]
            i = calls.get(frm, 0); calls[frm] = i + 1
            lst = SEQ.get(frm, ["none"]); ans = lst[min(i, len(lst) - 1)]
            body = ans.encode(); self.send_response(200)
            self.send_header("Content-Length", str(len(body))); self.end_headers()
            self.wfile.write(body); print("NEXT", frm, "->", ans, flush=True); return
        return super().do_GET()
os.chdir(sys.argv[1])
http.server.ThreadingHTTPServer(("127.0.0.1", 8000), H).serve_forever()
