// Renders the 3-second promo (promo.html) frame by frame and encodes a silent MP4 with ffmpeg.
//   node promo.js [out.mp4]            all 90 frames at 30 fps, 1920x1080
//   node promo.js --still 1.5 x.png    one frame, for checking
const { chromium } = require('playwright');
const http = require('http'), fs = require('fs'), path = require('path'), { execFileSync } = require('child_process');
const root = __dirname, FPS = 30, DUR = 3;
const types = { '.html': 'text/html', '.js': 'text/javascript', '.json': 'application/json' };
const srv = http.createServer((q, r) => { const f = path.join(root, decodeURIComponent(q.url.split('?')[0]));
  fs.readFile(f, (e, d) => { if (e) { r.writeHead(404); r.end(); return; } r.writeHead(200, { 'Content-Type': types[path.extname(f)] || 'application/octet-stream' }); r.end(d); }); });
srv.listen(8766, async () => {
  const b = await chromium.launch({ args: ['--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--ignore-gpu-blocklist'] });
  const p = await b.newPage({ viewport: { width: 1920, height: 1080 } });
  p.on('pageerror', e => console.log('ERR', e.message));
  await p.goto('http://localhost:8766/promo.html?t=0');
  await p.waitForFunction(() => document.title === 'ready', null, { timeout: 300000 });
  const wrap = await p.$('#wrap');
  const still = process.argv.indexOf('--still');
  if (still > 0) {
    await p.evaluate(t => window.renderAt(t), Number(process.argv[still + 1]));
    await wrap.screenshot({ path: process.argv[still + 2] || 'promo_still.png' });
  } else {
    const out = path.resolve(process.argv[2] || path.join(root, 'promo.mp4'));
    const dir = fs.mkdtempSync(path.join(require('os').tmpdir(), 'promo-'));
    for (let i = 0; i < FPS * DUR; i++) {
      await p.evaluate(t => window.renderAt(t), i / FPS);
      await wrap.screenshot({ path: path.join(dir, `f${String(i).padStart(3, '0')}.png`) });
      if (i % 10 === 0) console.log('frame', i);
    }
    execFileSync('ffmpeg', ['-y', '-loglevel', 'error', '-framerate', String(FPS), '-i', path.join(dir, 'f%03d.png'), '-an',
      '-c:v', 'libx264', '-pix_fmt', 'yuv420p', '-crf', '16', '-preset', 'slow', '-movflags', '+faststart', out]);
    fs.rmSync(dir, { recursive: true });
    console.log('wrote', out);
  }
  await b.close(); srv.close();
});
