"""Loopback HTTP fixture with range support and reproducible bytes."""
from http.server import ThreadingHTTPServer, BaseHTTPRequestHandler
import hashlib, re, time
from pathlib import Path
PROJECT=Path(__file__).resolve().parents[1]
SAMPLES={
 '/Relay-Report.pdf':(PROJECT/'report/Relay-Engineering-Report.pdf').read_bytes(),
 '/Experiment.csv':b'index,measurement\n'+b''.join(f'{i},{i%500}\n'.encode() for i in range(25600)),
 '/Performance.png':(PROJECT/'graphs/queue.png').read_bytes(),
 '/dummy.pdf':(PROJECT/'report/Relay-Engineering-Report.pdf').read_bytes(),
 '/nohead.txt':b'Fallback probe check',
 '/attachment':b'example text for the server supplied file name',
}
DATA = bytes(range(256)) * 16384
SHA = hashlib.sha256(DATA).hexdigest()


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def do_HEAD(self):
        if self.path=='/nohead.txt':
            self.send_error(405)
            return
        self.serve(False)

    def do_GET(self):
        self.serve(True)

    def serve(self, body):
        if self.path not in SAMPLES and self.path not in ('/demo.bin','/single.bin','/broken.bin'):
            self.send_error(404)
            return
        data=SAMPLES.get(self.path,DATA)
        n = len(data)
        r = self.headers.get('Range')
        a,b=0,n-1
        if r:
            m = re.fullmatch(r'bytes=(\d+)-(\d+)',r)
            if not m or not (0 <= int(m[1]) <= int(m[2]) < n):
                self.send_error(416)
                return
            a,b = map(int,m.groups())
        self.send_response(206 if r else 200)
        if r:
            self.send_header('Content-Range',f'bytes {a}-{b}/{n}')
        if self.path != '/single.bin':
            self.send_header('Accept-Ranges','bytes')
        if self.path=='/attachment':
            self.send_header('Content-Disposition','attachment; filename="Example file.txt"')
        self.send_header('ETag','"'+hashlib.sha256(data).hexdigest()+'"')
        self.send_header('Content-Length',str(b-a+1))
        self.end_headers()
        if body:
            try:
                for off in range(a,b+1,16384):
                    self.wfile.write(data[off:min(off+16384,b+1)])
                    if self.path=='/broken.bin':
                        return
                    time.sleep(.008)
            except (BrokenPipeError,ConnectionResetError):
                pass


if __name__=='__main__':
    print('http://127.0.0.1:8765/demo.bin\nSHA-256:',SHA,flush=True)
    ThreadingHTTPServer(('127.0.0.1',8765),Handler).serve_forever()
