import fs from 'fs'; import { chromium } from '/opt/npm-tools/node_modules/playwright/index.mjs';
export async function open(w, h) {
  const b = await chromium.launch({ executablePath: '/usr/bin/google-chrome', args: ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader', '--js-flags=--max-old-space-size=6000'] });
  const p = await b.newPage({ viewport: { width: w, height: h } }); p.on('pageerror', e => console.log('ERR', e.message)); p.on('console', m => m.type() === 'error' && console.log(m.text().slice(0, 300)));
  const T = { js: 'text/javascript', glb: 'model/gltf-binary', gltf: 'model/gltf+json', bin: 'application/octet-stream', jpg: 'image/jpeg', png: 'image/png', webp: 'image/webp' };
  await p.route('http://x.test/**', r => { const u = new URL(r.request().url()).pathname; if (u === '/') return r.fulfill({ contentType: 'text/html', body: `<body style="margin:0;background:#777"><canvas id=c></canvas><script type="importmap">{"imports":{"three":"/three/build/three.module.js","three/addons/":"/three/examples/jsm/"}}</script>` }); const f = u.startsWith('/three/') ? '/home/claude/game/node_modules' + u : '/tmp/ph' + decodeURIComponent(u); if (!fs.existsSync(f)) return r.fulfill({ status: 404 }); r.fulfill({ contentType: T[f.split('.').pop()] || 'text/plain', path: f }); });
  await p.goto('http://x.test/'); return [b, p];
}
