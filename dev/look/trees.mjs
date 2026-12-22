import { open } from './view.mjs'; import fs from 'fs'; import { execFileSync } from 'child_process';
fs.mkdirSync('trees', { recursive: true });
const [name, nodes] = [process.argv[2], (process.argv[3] || '').split(',')];
const [b, p] = await open(64, 64); await p.context().setDefaultTimeout?.(600000);
for (const nd of nodes) for (const ang of [0, 1.57]) {
  const r = await p.evaluate(async ([name, nd, ang]) => {
    const THREE = await import('three'), { GLTFLoader } = await import('three/addons/loaders/GLTFLoader.js');
    window.G ||= await new GLTFLoader().loadAsync(`/raw/${name}/${name}.gltf`); const S = new THREE.Scene(); S.add(G.scene);
    let o = null; G.scene.traverse(q => { if (q.name === nd) o = q; }); for (const q of G.scene.children) q.visible = !nd || q === o || !o; if (!o) o = G.scene;
    o.position.set(0, 0, 0); G.scene.traverse(q => { if (q.isMesh) { const m = q.material; m.side = 2; if (m.transparent || m.alphaTest) { m.transparent = false; m.alphaTest = .35; } m.metalness = 0; } });
    G.scene.rotation.y = ang; G.scene.updateMatrixWorld(true); const bx = new THREE.Box3().setFromObject(o), sz = bx.getSize(new THREE.Vector3()), ce = bx.getCenter(new THREE.Vector3());
    const W = 1024, H = Math.min(2048, Math.round(W * sz.y / sz.x)); window.R ||= new THREE.WebGLRenderer({ canvas: c, antialias: true, alpha: true, preserveDrawingBuffer: true }); R.setPixelRatio(1); R.setSize(W, H); R.setClearColor(0x3a4424, 0);
    S.add(new THREE.HemisphereLight(0xffffff, 0x8a8a7a, 2.2)); const d = new THREE.DirectionalLight(0xffffff, 1.6); d.position.set(-.5, 1.4, 1); S.add(d);
    const cam = new THREE.OrthographicCamera(-sz.x / 2, sz.x / 2, sz.y / 2, -sz.y / 2, .1, 200); cam.position.set(ce.x, ce.y, ce.z + 60); R.render(S, cam);
    return [c.toDataURL('image/png'), sz.toArray()];
  }, [name, nd, ang]);
  const f = `trees/${nd || name}_${ang ? 1 : 0}.png`; fs.writeFileSync(f, Buffer.from(r[0].split(',')[1], 'base64')); console.log(f, r[1].map(v => v.toFixed(2)).join('x'));
}
await b.close();
