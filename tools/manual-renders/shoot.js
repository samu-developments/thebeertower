const { chromium } = require('playwright');
const http = require('http'), fs = require('fs'), path = require('path');
const root = __dirname;
const types = { '.html': 'text/html', '.js': 'text/javascript', '.stl': 'application/octet-stream', '.json': 'application/json' };
const srv = http.createServer((q, r) => { const f = path.join(root, decodeURIComponent(q.url.split('?')[0]));
  fs.readFile(f, (e, d) => { if (e) { r.writeHead(404); r.end(); return; } r.writeHead(200, { 'Content-Type': types[path.extname(f)] || 'application/octet-stream' }); r.end(d); }); });
srv.listen(8765, async () => {
  const b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const names = process.argv.length > 2 ? process.argv.slice(2) : ['overview', 'inserts', 'magnets', 'positions', 'haloleds', 'electronics', 'scale', 'speaker', 'wiring', 'column', 'plates', 'cupbearing', 'cupon', 'sensor', 'glow', 'final'];
  const outDir = process.env.OUT || path.join(root, '..', '..', 'docs', 'img', 'assembly');
  fs.mkdirSync(outDir, { recursive: true });
  for (const n of names) {
    const p = await b.newPage({ viewport: { width: 1500, height: 1400 } });
    p.on('console', m => console.log(n, m.text())); p.on('pageerror', e => console.log(n, 'ERR', e.message));
    await p.goto(n === "wiring" ? "http://localhost:8765/wiring.html" : `http://localhost:8765/render.html?s=${n}`);
    await p.waitForFunction(() => document.title === 'done', null, { timeout: 180000 });
    await (await p.$('#wrap')).screenshot({ path: path.join(outDir, n + '.png') });
    console.log('ok', n); await p.close();
  }
  await b.close(); srv.close();
});
