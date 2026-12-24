from http.server import BaseHTTPRequestHandler,HTTPServer
from pathlib import Path
class Local(BaseHTTPRequestHandler):
 def do_GET(self):
  file={'/':'Boot.html','/monitor':'Monitor.html'}.get(self.path)
  if self.headers['Host']!='127.0.0.1:48356' or not file:return self.send_error(404)
  data=Path(file).read_bytes()
  self.send_response(200)
  self.send_header('Content-Type','text/html; charset=utf-8')
  self.send_header('Cache-Control','no-store')
  self.send_header('X-Frame-Options','DENY')
  self.end_headers()
  self.wfile.write(data)
HTTPServer(('127.0.0.1',48356),Local).serve_forever()
