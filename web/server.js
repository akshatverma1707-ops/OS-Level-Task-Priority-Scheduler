const http = require('http');
const fs = require('fs');
const path = require('path');
const { spawn } = require('child_process');
const readline = require('readline');
const root = __dirname;
let port = Number(process.env.SCHEDULER_PORT || 3210);
const firstPort = port;
const executable = process.env.SCHEDULER_EXECUTABLE || path.resolve(root, '..', process.platform === 'win32' ? 'scheduler-web.exe' : 'scheduler');
// The browser talks to one C++ process through its standard input and output.
let child, pending, messages = [], policy = 'priority', memory = 1024, slots = 2;
function start() {
  child = spawn(executable, ['--machine', '--memory', String(memory), '--slots', String(slots), ...(policy === 'fcfs' ? ['--fcfs'] : [])]);
  const instance = child;
  readline.createInterface({ input: child.stdout }).on('line', line => {
    if (line.startsWith('@STATE@')) {
      if (pending) { const done = pending; pending = null; try { done.resolve({ state: JSON.parse(line.slice(7)), messages }); } catch (e) { done.reject(e); } messages = []; }
    } else messages.push(line);
  });
  child.on('error', e => { if (instance === child && pending) { pending.reject(e); pending = null; } });
  child.on('exit', () => { if (instance === child && pending) { pending.reject(new Error('Scheduler exited')); pending = null; } });
}
// Only one request may wait for a snapshot at a time.
let serial = Promise.resolve();
function send(command) {
  const work = serial.then(() => new Promise((resolve, reject) => {
    if (!child || child.exitCode !== null) return reject(new Error('Scheduler is not running'));
    pending = { resolve, reject }; messages = [];
    child.stdin.write((command ? command + '\n' : '') + 'snapshot\n');
  }));
  serial = work.catch(() => { }); return work;
}
start();
const allowed = /^(add \d+ \d+ \d+(?: \d+)?|tick (?:[1-9]|[1-9]\d|100)|suspend \d+|resume \d+|kill \d+|resource \d+|request \d+ \d+|release \d+ \d+|deadlock)$/;
const server = http.createServer(async (req, res) => {
  const origin = req.headers.origin;
  if (origin && origin !== `http://127.0.0.1:${port}` && origin !== `http://localhost:${port}`) { res.writeHead(403); return res.end('Forbidden'); }
  if (req.url === '/api/state' && req.method === 'GET') {
    try {
      const result = await send('');
      res.writeHead(200, { 'Content-Type': 'application/json', 'Cache-Control': 'no-store' });
      return res.end(JSON.stringify(result));
    } catch (error) {
      res.writeHead(500);
      return res.end(error.message);
    }
  }
  if (req.url === '/api/command' && req.method === 'POST') {
    let body = ''; req.on('data', chunk => { body += chunk; if (body.length > 1024) req.destroy(); });
    req.on('end', async () => {
      try {
        const data = JSON.parse(body); if (typeof data.command !== 'string' || !allowed.test(data.command)) { res.writeHead(400); return res.end('Invalid command'); }
        const result = await send(data.command); res.writeHead(200, { 'Content-Type': 'application/json' }); res.end(JSON.stringify(result));
      } catch (e) { res.writeHead(500); res.end(e.message); }
    }); return;
  }
  if (req.url === '/api/reset' && req.method === 'POST') {
    let body = ''; req.on('data', c => body += c); req.on('end', async () => {
      try {
        const data = JSON.parse(body); if (!['fcfs', 'priority'].includes(data.policy)) throw Error('Invalid policy');
        if (!Number.isSafeInteger(data.memory) || data.memory < 1 || data.memory > 2147483647 || !Number.isInteger(data.slots) || data.slots < 1 || data.slots > 256) throw Error('Enter a valid memory capacity and 1 to 256 slots.');
        await serial; child.kill(); policy = data.policy; memory = data.memory; slots = data.slots; start(); const result = await send(''); res.writeHead(200, { 'Content-Type': 'application/json' }); res.end(JSON.stringify(result));
      } catch (e) { res.writeHead(400); res.end(e.message); }
    }); return;
  }
  const files = { '/': 'index.html', '/app.js': 'app.js', '/style.css': 'style.css' }; const name = files[req.url];
  if (req.method !== 'GET' || !name) { res.writeHead(404); return res.end('Not found'); }
  res.writeHead(200, { 'Content-Type': name.endsWith('.js') ? 'text/javascript' : name.endsWith('.css') ? 'text/css' : 'text/html' }); fs.createReadStream(path.join(root, name)).pipe(res);
});
// An existing copy can use the default port, so try the next available port.
server.on('error', error => {
  if (error.code === 'EADDRINUSE' && port < firstPort + 20) {
    port++;
    server.listen(port, '127.0.0.1');
  } else {
    console.error(`Could not start the web server: ${error.message}`);
    if (child) child.kill();
    process.exitCode = 1;
  }
});
server.on('listening', () => console.log(`Open http://127.0.0.1:${port} - press Ctrl+C to stop.`));
server.listen(port, '127.0.0.1');
process.on('SIGINT', () => { child.kill(); server.close(); });
process.on('SIGTERM', () => { child.kill(); server.close(); });
process.on('exit', () => { if (child) child.kill(); });
