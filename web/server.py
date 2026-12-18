"""Локальный мост между UART одной платы и браузером."""
import json
import re
import threading
import time
from collections import deque
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

import serial
from serial.tools.list_ports import comports

ADDRESS = '127.0.0.1:8765'
ROOT = Path(__file__).parent
lock = threading.Lock()


def ports():
    return sorted(p.device for p in comports() if re.fullmatch(r'/dev/tty(USB|ACM)\d+', p.device))


class Bridge:
    def __init__(self):
        self.device = None
        self.reset()

    def reset(self):
        self.nodes = {}
        self.events = deque(maxlen=60)
        self.owner = None
        self.color = None
        self.error = ''
        self.buffer = b''

    def event(self, kind, message):
        self.events.appendleft([time.strftime('%H:%M:%S'), kind, message])

    def disconnect(self):
        if self.device:
            self.device.close()
            self.device = None
        self.reset()

    def connect(self, port):
        if port not in ports():
            raise ValueError('Порт недоступен')
        self.disconnect()
        dev = serial.Serial(baudrate=115200, timeout=0, write_timeout=0.3, exclusive=True)
        dev.port = port
        dev.dtr = dev.rts = False
        dev.open()
        self.device = dev
        self.event('usb', 'Открыт ' + port)

    def parse(self, line):
        now = time.monotonic()
        if '[START]' in line:
            self.nodes.clear()
            self.owner = self.color = None
            self.event('usb', 'Запуск ESP32')
        elif m := re.match(r'\[NET\] self=(\d+) LED=(\w+) light=(\d+)', line):
            self.owner, self.color, light = m.groups()
            self.update(self.owner, light, now)
        elif m := re.match(r'id=(\d+) light=(\d+) age=(\d+) ms', line):
            self.update(m[1], m[2], now - int(m[3])/1000)
        elif m := re.match(r'\[STALE\] id=(\d+)', line):
            self.remove(m[1])
        elif m := re.match(r'\[LED\] (local|remote) (\w+).* author=(\d+)', line):
            self.color = m[2]
            self.event(m[2], 'Узел ' + m[3])
        elif line.startswith('[ERROR]'):
            self.event('lost', 'Ошибка радиомодуля')

    def update(self, node, light, stamp):
        if node not in self.nodes:
            self.event('join', 'Подключён ' + node)
        self.nodes[node] = (int(light), stamp)

    def remove(self, node):
        if self.nodes.pop(node, None):
            self.event('lost', 'Нет связи с ' + node)

    def poll(self):
        if self.device:
            self.buffer += self.device.read_all()
            while b'\n' in self.buffer:
                line, self.buffer = self.buffer.split(b'\n', 1)
                self.parse(line.decode(errors='ignore').strip())
            self.buffer = self.buffer[-512:]
            for node, (_, stamp) in list(self.nodes.items()):
                if time.monotonic() - stamp >= 6:
                    self.remove(node)

    def state(self):
        ready = self.owner in self.nodes
        return dict(port=self.device.port if self.device else None, error=self.error,
                    color=self.color if ready else None, events=list(self.events),
                    nodes={k: v[0] for k, v in self.nodes.items()} if ready else {})


bridge = Bridge()


def monitor():
    while True:
        with lock:
            try:
                bridge.poll()
            except OSError:
                bridge.disconnect()
                bridge.error = 'Соединение USB потеряно. Подключите плату повторно.'
        time.sleep(.04)


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def reply(self, data, mime='application/json', status=200):
        if not isinstance(data, bytes):
            data = json.dumps(data).encode()
        self.send_response(status)
        self.send_header('Content-Type', mime + '; charset=utf-8')
        self.send_header('Content-Length', str(len(data)))
        self.send_header('Cache-Control', 'no-store')
        self.send_header('X-Frame-Options', 'DENY')
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.headers.get('Host') != ADDRESS:
            return self.send_error(403)
        if self.path == '/state':
            with lock:
                state = bridge.state()
            return self.reply(state)
        if self.path == '/ports':
            return self.reply(ports())
        files = {'/': ('index.html','text/html'), '/app.js': ('app.js','text/javascript'),
                 '/style.css': ('style.css','text/css')}
        if self.path not in files:
            return self.send_error(404)
        name, mime = files[self.path]
        self.reply((ROOT / name).read_bytes(), mime)

    def do_POST(self):
        if (self.headers.get('Host') != ADDRESS or self.headers.get('Origin') != 'http://' + ADDRESS
                or self.headers.get('X-Mesh') != '1'):
            return self.send_error(403)
        try:
            size = int(self.headers.get('Content-Length', '0'))
            if not 0 <= size <= 64:
                return self.send_error(400)
            arg = self.rfile.read(size).decode()
            with lock:
                if self.path == '/connect':
                    bridge.connect(arg)
                elif self.path == '/disconnect':
                    bridge.disconnect()
                elif self.path == '/key' and arg in ('1','2','3','4'):
                    if not bridge.device or bridge.owner not in bridge.nodes:
                        raise ValueError('Нет данных с платы')
                    bridge.device.write(arg.encode())
                else:
                    return self.send_error(400)
            self.reply({})
        except (ValueError, OSError) as exc:
            self.reply({'error': str(exc)}, status=400)


if __name__ == '__main__':
    httpd = ThreadingHTTPServer(('127.0.0.1', 8765), Handler)
    threading.Thread(target=monitor, daemon=True).start()
    print('http://' + ADDRESS, flush=True)
    try:
        httpd.serve_forever()
    except KeyboardInterrupt:
        with lock:
            bridge.disconnect()
