// Where the main menu's camera stands on every map. Written to export/shots.json.
import fs from 'fs';
import { open } from './lib.mjs';
const { browser, page } = await open();
const ids = await page.evaluate(() => Object.keys(__bs.MAPS)), out = {};
for (const id of ids) { try { out[id] = await page.evaluate(m => { __bs.loadMap(m); const s = __bs.menuShot(); return { cx: s.cx, cz: s.cz, tx: s.tx, tz: s.tz, rx: s.rx, rz: s.rz, g: __bs.maxH ? __bs.maxH(s.cx, s.cz, .3) : 0 }; }, id); } catch (e) { console.log(id, e.message.slice(0, 200)); } }
fs.writeFileSync('export/shots.json', JSON.stringify(out)); console.log(JSON.stringify(out)); await browser.close();
