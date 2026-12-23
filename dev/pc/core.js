// Block Strike — PC server (core).
// Serves the game to your browser and to friends' browsers, relays multiplayer messages, keeps profiles, runs the invite
// link, and keeps the game up to date. The launcher (server.js) starts this file: either the copy inside the app, or a newer
// one that the updater downloaded into the data folder, so most updates never need a new download.
// Your own game (the lobby host) runs the match; this server only passes messages between players.
'use strict';
const BS = global.__BS || {};
const http = require('http');
const fs = require('fs');
const path = require('path');
const os = require('os');
const { exec, spawn } = require('child_process');
const https = require('https');
const crypto = require('crypto');
const { WebSocketServer } = BS.ws || require('ws');

// ---------- log file + keep the window open on errors, so a failed start can be read ----------
const LOG_DIR = BS.appDir || (process.pkg ? path.dirname(process.execPath) : __dirname);
const LOG = path.join(LOG_DIR, 'BlockStrike-log.txt');
try { fs.writeFileSync(LOG, `Block Strike log ${new Date().toISOString()}\n${process.platform} ${process.arch} node ${process.version} ${os.release()}\n`); } catch (e) {}
const log = (...a) => { const line = a.map(String).join(' '); console.log(line); try { fs.appendFileSync(LOG, line + '\n'); } catch (e) {} };
function fatal(msg, err) {
  log(''); log('  Block Strike could not start: ' + msg);
  if (err) log('  ' + (err.stack || err.message || err));
  log('  A copy of this message is in ' + LOG);
  if (process.stdin.isTTY) { log('\n  Press Enter to close this window.'); process.stdin.resume(); process.stdin.once('data', () => process.exit(1)); }
  else setTimeout(() => process.exit(1), 60000);
}
process.on('uncaughtException', err => { if (BS.onCrash) BS.onCrash(err); fatal('unexpected error', err); });

const CORE_VERSION = '1.33.2';
const VERSION = BS.version || CORE_VERSION;
const START_PORT = Number(process.env.BS_PORT || process.env.PORT || process.argv[2] || 27015);
const PORTS = [START_PORT, 27016, 27017, 27018, 27019, 27020, 28015, 28960, 29015, 31415, 37015, 41015, 0];
const ROOT = BS.bundledPublic || path.join(__dirname, 'public');

const THREE_CDN = 'https://cdn.jsdelivr.net/npm/three@0.160.0/build/three.module.js';
let html, threeJs, gameVersion = VERSION;
// the game page: the newest one the updater installed, or the one inside the app
const verOf = h => (String(h).match(/const GAME_VERSION = '(\d+\.\d+\.\d+)'/) || [])[1];
function prepHtml(raw) { return raw.replace(THREE_CDN, '/three.module.js').replace('<head>', '<head>\n<script>window.BS_SERVER = true;</script>'); } // the 3D engine ships with the app
try {
  html = prepHtml(fs.readFileSync(BS.gameFile || path.join(ROOT, 'index.html'), 'utf8'));
  threeJs = fs.readFileSync(path.join(ROOT, 'three.module.js'));
  gameVersion = verOf(html) || gameVersion;
} catch (e) {
  try { html = prepHtml(fs.readFileSync(path.join(ROOT, 'index.html'), 'utf8')); threeJs = fs.readFileSync(path.join(ROOT, 'three.module.js')); gameVersion = verOf(html) || BS.bundledVersion || VERSION; }
  catch (e2) { fatal('the game files are missing next to the server', e2); }
}

// ---------- player profiles (coins, skins, rank), kept outside the game folder so updates don't touch them ----------
const DATA_DIR = BS.dataDir || (process.platform === 'win32' ? path.join(process.env.APPDATA || os.homedir(), 'BlockStrike')
  : process.platform === 'darwin' ? path.join(os.homedir(), 'Library', 'Application Support', 'BlockStrike') : path.join(os.homedir(), '.local', 'share', 'blockstrike'));
const PROF_FILE = path.join(DATA_DIR, 'profiles.json');
let profiles = {};
try { profiles = JSON.parse(fs.readFileSync(PROF_FILE, 'utf8')) || {}; } catch (e) { profiles = {}; }
let profSaveT = null;
function saveProfiles() {
  clearTimeout(profSaveT);
  profSaveT = setTimeout(() => {
    try { fs.mkdirSync(DATA_DIR, { recursive: true }); const tmp = PROF_FILE + '.tmp'; fs.writeFileSync(tmp, JSON.stringify(profiles)); fs.renameSync(tmp, PROF_FILE); }
    catch (e) { log('  Could not save profiles: ' + e.message); }
  }, 400);
}
const pinHash = (pin, salt) => crypto.scryptSync(String(pin), salt, 32).toString('hex');
const fails = new Map(); // address -> [count, first time]
const PIN_KEY = crypto.randomBytes(32), pinOk = new Map();
// ---------- market ----------
// Listings live here; a listed skin leaves its owner's profile at once. Everything owed to a player (coins from a sale, a bought or returned
// skin) waits in their "box" as a numbered receipt. The game applies each number once and its next save names it, which clears it here.
const MARKET_FILE = path.join(DATA_DIR, 'market.json'); let market = [];
try { const m = JSON.parse(fs.readFileSync(MARKET_FILE, 'utf8')); if (Array.isArray(m)) market = m; } catch (e) {}
function writeAtomic(f, d) { fs.mkdirSync(DATA_DIR, { recursive: true }); fs.writeFileSync(f + '.tmp', JSON.stringify(d)); fs.renameSync(f + '.tmp', f); }
function saveMarket() { try { writeAtomic(MARKET_FILE, market); clearTimeout(profSaveT); writeAtomic(PROF_FILE, profiles); } catch (e) { log('  Could not save the market: ' + e.message); } } // both together: a trade must not be half saved
function settle(p) { // called with a fresh save: clear receipts it has applied, take out skins that are on the market
  const d = p.data, strip = []; if (!d) return strip; const seen = new Set(Array.isArray(d.mk) ? d.mk : []), gone = new Set(p.gone || []);
  if (p.box) p.box = p.box.filter(b => !seen.has(b.id));
  if (Array.isArray(d.inv) && gone.size) d.inv = d.inv.filter(i => { if (i && gone.has(i.u)) { strip.push(i.u); return false; } return true; }); return strip;
}
const owed = p => (p.box || []).reduce((a, b) => a + Math.min(0, b.c | 0), 0);
function marketApi(b, p) {
  const box = p.box || (p.box = []), id = () => crypto.randomBytes(8).toString('hex'), done = x => { saveMarket(); return { ok: true, box: p.box, ...x }; };
  if (b.op === 'box') return { ok: true, box };
  if (b.op === 'sell') {
    const price = Number(b.price); if (!Number.isInteger(price) || price < 1 || price > 1e6) return { ok: false, why: 'price' };
    if (market.filter(l => l.by === p.name).length >= 30) return { ok: false, why: 'full' };
    const inv = p.data && Array.isArray(p.data.inv) ? p.data.inv : [], i = inv.findIndex(x => x && x.u === b.u && x.s === b.s); if (i < 0 || typeof b.s !== 'string' || b.s.startsWith('ch_') || !/^[a-z0-9_]{2,24}(#[1-9]\d{0,2})?$/.test(b.s)) return { ok: false, why: 'item' };
    inv.splice(i, 1); p.gone = [...(p.gone || []), String(b.u)].slice(-2000); market.push({ id: id(), s: b.s, p: price, by: p.name, t: Date.now() }); return done({ strip: [String(b.u)] });
  }
  const k = market.findIndex(l => l.id === b.id), l = market[k]; if (!l) return { ok: false, why: 'gone' };
  if (b.op === 'cancel') { if (l.by !== p.name) return { ok: false, why: 'gone' }; market.splice(k, 1); box.push({ id: id(), kind: 'back', s: l.s, c: 0, add: 1 }); return done(); }
  if (b.op === 'buy') {
    if (l.by === p.name) return { ok: false, why: 'own' }; if (l.p !== b.price) return { ok: false, why: 'gone' };
    if (!p.data || (Math.floor(+p.data.coins) || 0) + owed(p) < l.p) return { ok: false, why: 'coins' };
    market.splice(k, 1); box.push({ id: id(), kind: 'buy', s: l.s, c: -l.p, add: 1 }); const q = profiles[l.by.toLowerCase()]; if (q) (q.box || (q.box = [])).push({ id: id(), kind: 'sale', s: l.s, c: l.p, by: p.name, t: Date.now() }); return done();
  }
  return { ok: false, why: 'bad' };
}
function profileApi(body, addr) {
  const name = String(body.name || '').replace(/[^A-Za-z0-9 _\-]/g, '').trim().slice(0, 16), pin = String(body.pin || '');
  if (!name || !/^\d{4,8}$/.test(pin)) return { ok: false, why: 'bad' };
  const key = name.toLowerCase(), p = profiles[key];
  const f = fails.get(addr); if (f && Date.now() - f[1] > 10 * 60000) fails.delete(addr);
  if (fails.has(addr) && fails.get(addr)[0] >= 8) return { status: 429, ok: false, why: 'slow' };
  const check = () => { if (!p) return false; const q = crypto.createHmac('sha256', PIN_KEY).update(key + ':' + pin).digest('hex'); if (pinOk.get(key) === q + p.hash) return true; // already proved since the server started: the slow hash stalls a running match
    if (crypto.timingSafeEqual(Buffer.from(pinHash(pin, p.salt), 'hex'), Buffer.from(p.hash, 'hex'))) { pinOk.set(key, q + p.hash); return true; } const g = fails.get(addr) || [0, Date.now()]; g[0]++; fails.set(addr, g); return false; };
  const okData = d => d && typeof d === 'object' && !Array.isArray(d) && JSON.stringify(d).length < 300000;
  if (body.op === 'create') {
    if (p) return { ok: false, why: 'taken' };
    if (Object.keys(profiles).length >= 500) return { ok: false, why: 'bad' };
    const salt = crypto.randomBytes(16).toString('hex');
    profiles[key] = { name, salt, hash: pinHash(pin, salt), data: okData(body.data) ? body.data : null, ts: Date.now() };
    saveProfiles(); log('  New profile: ' + name);
    return { ok: true, name };
  }
  if (!p) return { ok: false, why: 'missing' };
  if (!check()) return { ok: false, why: 'pin' };
  if (body.op === 'login') return { ok: true, name: p.name, data: p.data };
  if (body.op === 'save') { if (!okData(body.data)) return { ok: false, why: 'bad' }; p.data = body.data; p.ts = Date.now(); const strip = settle(p); saveProfiles(); return { ok: true, strip, box: p.box || [] }; }
  if (body.market) return marketApi(body, p);
  return { ok: false, why: 'bad' };
}
// requests that come through a tunnel (Cloudflare etc.) arrive from this PC but are really from the internet
const viaProxy = req => !!(req.fromTunnel || req.headers['cf-connecting-ip'] || req.headers['x-forwarded-for'] || req.headers['cf-ray']);
const clientAddr = req => String(req.headers['cf-connecting-ip'] || req.headers['x-forwarded-for'] || req.socket.remoteAddress || '').split(',')[0].trim();

// ---------- one-click invite link: run a Cloudflare quick tunnel for the player ----------
// cloudflared prints a random https://....trycloudflare.com address that forwards to this server. The game's Online tab
// starts and stops it, so nobody has to type commands into PowerShell.
const TUN = { proc: null, url: '', state: 'off', err: '', checkT: null, tries: 0, tail: [], since: 0, via: 'cloudflare' };
const BK = { proc: null, url: '', state: 'off', err: '', checkT: null, armT: null, tries: 0, tail: [] }; // the backup link: off, busy, live or error
const BK_AFTER = Number(process.env.BS_BK_AFTER) || 60000, BK_TRIES = 3, BK_AGAIN = Number(process.env.BS_BK_AGAIN) || 15000;
const TUN_TRIES = 5, TUN_WAIT = Number(process.env.BS_TUN_WAIT) || 25000;
function cloudflaredBin() {
  const c = [];
  if (process.platform === 'win32') {
    const pf86 = process.env['ProgramFiles(x86)'] || 'C:\\Program Files (x86)', pf = process.env.ProgramFiles || 'C:\\Program Files', la = process.env.LOCALAPPDATA || '';
    c.push(path.join(LOG_DIR, 'cloudflared.exe'), path.join(pf86, 'cloudflared', 'cloudflared.exe'), path.join(pf, 'cloudflared', 'cloudflared.exe'), path.join(la, 'Microsoft', 'WinGet', 'Links', 'cloudflared.exe'));
  } else c.push(path.join(LOG_DIR, 'cloudflared'), '/opt/homebrew/bin/cloudflared', '/usr/local/bin/cloudflared', '/usr/bin/cloudflared');
  for (const f of c) { try { if (f && fs.statSync(f).isFile()) return f; } catch (e) {} }
  return 'cloudflared';
}
function startTunnel() {
  if (TUN.proc || BK.state === 'busy' || (TUN.state !== 'off' && TUN.state !== 'error')) return;
  Object.assign(TUN, { state: 'starting', url: '', err: '', tries: 0, tail: [], since: 0, via: 'cloudflare' }); BK.state = 'off'; armBackup(); runTunnel();
}
// Cloudflare gets a minute to itself. After that the backup starts as well, and the first link that works is the one the player gets.
function armBackup() { clearTimeout(BK.armT); BK.armT = setTimeout(() => { if (TUN.via === 'cloudflare' && ['starting', 'connecting', 'publishing'].includes(TUN.state)) { log('  Invite link: Cloudflare is taking a while. Trying the backup link too.'); BK.tries = 0; runBackup(); } }, BK_AFTER); }
// One attempt. Cloudflare sometimes refuses or drops a new link, and some networks block its usual connection (QUIC over UDP),
// so a failed attempt is followed by another, every second one over plain HTTPS (http2). The player only hears about it if all fail.
function runTunnel() {
  clearTimeout(TUN.checkT); const http2 = TUN.tries++ % 2 === 1; let p, up = false, over = false, probeT = null; TUN.url = ''; TUN.state = 'starting';
  // the first attempt is the plain command. From the third on, cloudflared gets an empty settings file of ours, because one left
  // by another use of it stops free links from working
  const cfg = path.join(DATA_DIR, 'cloudflared-empty.yml'); let conf = []; if (TUN.tries === 3 || TUN.tries === 4) try { fs.mkdirSync(DATA_DIR, { recursive: true }); fs.writeFileSync(cfg, ''); conf = ['--config', cfg]; } catch (e) {}
  const failed = why => { // this attempt is over: try again, or say why not
    if (over || (p && TUN.proc !== p)) return; over = true; clearTimeout(TUN.checkT); clearTimeout(probeT); TUN.proc = null; TUN.url = ''; try { if (p) p.kill(); } catch (e) {}
    log('  Invite link: attempt ' + TUN.tries + ' failed (' + why + ').' + (TUN.tail.length ? ' cloudflared said: ' + TUN.tail[TUN.tail.length - 1] : ''));
    if (why !== 'missing' && why !== 'blocked' && TUN.tries < TUN_TRIES) { TUN.state = 'starting'; TUN.checkT = setTimeout(runTunnel, why === 'busy' ? 6000 : 1500); return; }
    TUN.err = why; if (why === 'missing') { clearTimeout(BK.armT); if (BK.state !== 'busy') { TUN.state = 'error'; return; } } // not installed: the game offers to install it, or the backup
    TUN.via = 'backup'; TUN.state = 'starting'; clearTimeout(BK.armT); if (BK.state === 'error') { TUN.state = 'error'; return; } if (BK.state !== 'busy') { BK.tries = 0; runBackup(); }
  };
  TUN.proc = null;
  try { p = spawn(cloudflaredBin(), ['tunnel', ...conf, '--no-autoupdate', ...(http2 ? ['--protocol', 'http2'] : []), '--url', 'http://localhost:' + port], { windowsHide: true }); }
  catch (e) { return failed(e.code === 'ENOENT' ? 'missing' : 'blocked'); }
  TUN.proc = p;
  p.on('error', e => failed(e.code === 'ENOENT' ? 'missing' : ['EACCES', 'EPERM', 'UNKNOWN'].includes(e.code) ? 'blocked' : 'exited'));
  const live = () => { if (over || TUN.proc !== p) return; clearTimeout(TUN.checkT); clearTimeout(probeT); if (TUN.state === 'live') return; TUN.state = 'live'; killBackup(); log('  Invite link is live: ' + TUN.url); };
  // a version of cloudflared that words its messages differently: if the link itself answers, it is live
  const probe = () => { if (over || TUN.proc !== p || !TUN.url || TUN.state === 'live') return; const q = https.get(TUN.url + '/api/info', { timeout: 4000 }, x => { x.resume(); if (x.statusCode === 200) live(); else probeT = setTimeout(probe, 3000); }); q.on('error', () => { probeT = setTimeout(probe, 3000); }); q.on('timeout', () => q.destroy()); };
  let why = '', buf = '';
  const onLine = t => {
    if (!t.trim()) return; if (/ERR|error|failed|WRN/i.test(t)) { TUN.tail.push(t.trim().slice(0, 300)); if (TUN.tail.length > 12) TUN.tail.shift(); }
    // cloudflared names its own service (api.trycloudflare.com) when a request fails: that is not a link
    const m = t.match(/https:\/\/(?!api\.)[a-z0-9]+(?:-[a-z0-9]+)+\.trycloudflare\.com/);
    if (m && !TUN.url) { TUN.url = m[0]; TUN.state = 'connecting'; log('  Invite link: ' + TUN.url + ' (going live...)'); probeT = setTimeout(probe, 9000); }
    if (/\b429\b|Too Many Requests/i.test(t)) why = 'busy';
    else if (/failed to request quick Tunnel|Unauthorized/i.test(t)) why = /dial tcp|lookup|timeout|refused|no such host|TLS|certificate/i.test(t) ? 'network' : 'cloudflare';
    // connected. The address may still not exist for anyone: Cloudflare publishes the name separately, sometimes many minutes later
    if (!up && TUN.url && /Registered tunnel connection|Connection [0-9a-f-]+ registered/i.test(t)) { up = true; clearTimeout(TUN.checkT); clearTimeout(probeT); TUN.state = 'publishing'; TUN.since = Date.now(); log('  Invite link: connected. Waiting for Cloudflare to publish the address...'); waitName(p, live); }
  };
  const onData = d => { buf += d; const L = buf.split(/\r?\n/); buf = L.pop().slice(-4000); for (const t of L) onLine(t); };
  p.stdout.on('data', onData); p.stderr.on('data', onData);
  TUN.checkT = setTimeout(() => failed(TUN.url ? 'udp' : why || 'network'), TUN_WAIT); // no connection: try the other way
  p.on('close', () => {
    if (buf) onLine(buf); if (over || TUN.proc !== p) return;
    if (TUN.state === 'live') { TUN.tries = 0; TUN.since = 0; armBackup(); log('  Invite link dropped.'); } // it worked and then stopped: make a new one
    failed(why || 'exited');
  });
}
// Is the name in public DNS? Asked over HTTPS from Google and Cloudflare, never this PC's own lookup: asking that too early makes it
// remember "no such name". true, false, or null when neither could be asked.
function nameExists(host, cb) {
  const Q = process.env.BS_DNS ? [process.env.BS_DNS] : ['https://dns.google/resolve', 'https://cloudflare-dns.com/dns-query']; let left = Q.length, said = null, done = false;
  const got = v => { if (done) return; if (v !== null) said = said || v; if (v || !--left) { done = true; cb(said); } };
  for (const u of Q) {
    let once = false; const one = v => { if (!once) { once = true; got(v); } };
    const q = (u.startsWith('http:') ? http : https).get(u + '?type=A&name=' + host, { headers: { Accept: 'application/dns-json' }, timeout: 5000 }, x => { let d = ''; x.on('data', c => { d += c; }); x.on('end', () => { try { const j = JSON.parse(d); one(j.Status === 0 && Array.isArray(j.Answer) && j.Answer.length > 0 ? true : j.Status === 3 || j.Status === 0 ? false : null); } catch (e) { one(null); } }); });
    q.on('error', () => one(null)); q.on('timeout', () => q.destroy());
  }
}
function waitName(p, live) {
  if (TUN.proc !== p || !TUN.url) return;
  nameExists(new URL(TUN.url).host, yes => {
    if (TUN.proc !== p || TUN.state !== 'publishing') return; if (yes) return live();
    if (yes === null) { // this network can't ask: try the link itself
      const q = https.get(TUN.url + '/api/info', { timeout: 4000 }, x => { x.resume(); if (x.statusCode === 200 && TUN.proc === p) live(); }); q.on('error', () => {}); q.on('timeout', () => q.destroy());
    }
    TUN.checkT = setTimeout(() => waitName(p, live), Date.now() - TUN.since < 60000 ? 4000 : 12000);
  });
}
// ---------- the backup link: localhost.run, through the SSH program that comes with Windows, macOS and Linux ----------
// It starts by itself when Cloudflare is slow or fails, or when the player presses its button. It gets a door of its own, so visitors
// through it can never pass for the person at this PC, and it is tried from the outside (page and game connection) before it counts as live.
let tunDoor = null;
function openDoor(cb) {
  if (tunDoor) return cb(tunDoor.address().port);
  const d = http.createServer((q, a) => { q.fromTunnel = true; server.emit('request', q, a); });
  d.on('upgrade', (q, k, h) => { q.fromTunnel = true; server.emit('upgrade', q, k, h); });
  d.on('error', () => cb(0)); d.listen(0, '127.0.0.1', () => { tunDoor = d; cb(d.address().port); });
}
function sshBin() { const f = path.join(process.env.SystemRoot || 'C:\\Windows', 'System32', 'OpenSSH', 'ssh.exe'); try { if (process.platform === 'win32' && fs.statSync(f).isFile()) return f; } catch (e) {} return 'ssh'; }
function startBackup() { // the button
  if (BK.state === 'busy' || TUN.state === 'live') return; clearTimeout(BK.armT);
  if (!TUN.proc && (TUN.state === 'off' || TUN.state === 'error')) Object.assign(TUN, { state: 'starting', url: '', err: '', tries: 1, tail: [], since: 0, via: 'backup' });
  BK.tries = 0; runBackup();
}
function killBackup() { clearTimeout(BK.checkT); clearTimeout(BK.armT); const p = BK.proc; Object.assign(BK, { proc: null, url: '', state: 'off', err: '' }); if (p) try { p.kill(); } catch (e) {} }
function runBackup() {
  clearTimeout(BK.checkT); Object.assign(BK, { proc: null, url: '', state: 'busy', err: '', tail: [] }); BK.tries++;
  openDoor(door => {
    if (BK.state !== 'busy' || BK.proc) return;
    try { fs.mkdirSync(DATA_DIR, { recursive: true }); } catch (e) {}
    let p, over = false, buf = '', was = false;
    const failed = why => {
      if (over || (p && BK.proc !== p)) return; over = true; clearTimeout(BK.checkT); BK.proc = null; BK.url = ''; try { if (p) p.kill(); } catch (e) {}
      log('  Backup link failed (' + why + ').' + (BK.tail.length ? ' ssh said: ' + BK.tail.slice(-3).join(' | ') : ''));
      if (was) { log('  Backup link dropped: making a new one.'); BK.tries = 0; } // it worked and then stopped
      if (TUN.via === 'backup') { TUN.url = ''; TUN.state = 'starting'; }
      if (why !== 'nossh' && BK.tries < BK_TRIES) { BK.checkT = setTimeout(runBackup, was ? 1500 : BK_AGAIN); return; }
      BK.state = 'error'; BK.err = why; if (TUN.via === 'backup') { TUN.state = 'error'; TUN.err = why; }
    };
    if (!door) return failed('backup');
    try { p = spawn(process.env.BS_SSH || sshBin(), ['-o', 'StrictHostKeyChecking=accept-new', '-o', 'UserKnownHostsFile="' + path.join(DATA_DIR, 'backup-link-host').replace(/\\/g, '/') + '"', '-o', 'ServerAliveInterval=30', '-o', 'ExitOnForwardFailure=yes', '-o', 'ConnectTimeout=15', '-R', '80:127.0.0.1:' + door, 'nokey@localhost.run'], { windowsHide: true }); }
    catch (e) { return failed('nossh'); }
    BK.proc = p; p.on('error', e => failed(e.code === 'ENOENT' ? 'nossh' : 'backup')); p.stdin.on('error', () => {});
    const onLine = t => {
      if (!t.trim()) return; BK.tail.push(t.trim().slice(0, 200)); if (BK.tail.length > 12) BK.tail.shift();
      const m = t.match(/tunneled with tls termination,?\s*(https:\/\/[a-z0-9-]+\.(?:lhr\.life|lhr\.rocks|lhrtunnel\.link|localhost\.run))/); if (!m || m[1] === BK.url) return;
      BK.url = m[1]; clearTimeout(BK.checkT); if (TUN.via === 'backup') { TUN.url = BK.url; TUN.state = 'connecting'; } log('  Backup link: ' + BK.url + ' (testing it...)'); tryOut(0); // the service changes the address every few hours
    };
    const good = () => { // it works: this is the link now, and Cloudflare's attempt can stop
      if (TUN.via !== 'backup') { clearTimeout(TUN.checkT); const c = TUN.proc; TUN.proc = null; if (c) try { c.kill(); } catch (e) {} }
      was = true; BK.state = 'live'; Object.assign(TUN, { via: 'backup', url: BK.url, state: 'live', err: '' }); log('  Backup link is live: ' + BK.url);
    };
    const tryOut = n => {
      if (over || BK.proc !== p) return; const W = (BS.ws || require('ws')).WebSocket || BS.ws, url = BK.url; let done = false, w;
      const end = ok => { if (done || over || BK.proc !== p || BK.url !== url) return; done = true; try { w.close(); } catch (e) {} if (ok) good(); else if (n < 8) BK.checkT = setTimeout(() => tryOut(n + 1), 2500); else failed('backup'); };
      try { w = new W((process.env.BS_BACKUP_WS || url.replace('https:', 'wss:')) + '/ws', { handshakeTimeout: 6000 }); } catch (e) { return end(false); }
      w.on('message', m => { let j = {}; try { j = JSON.parse(m); } catch (e) {} if (j.t === 'welcome') end(true); }); w.on('error', () => end(false)); w.on('close', () => end(false));
    };
    const onData = d => { buf += d; const L = buf.split(/\r?\n/); buf = L.pop().slice(-4000); for (const t of L) onLine(t); };
    p.stdout.on('data', onData); p.stderr.on('data', onData); BK.checkT = setTimeout(() => failed('backup'), 30000);
    p.on('close', () => { if (buf) onLine(buf); failed('backup'); });
  });
}
function stopTunnel() { killBackup(); clearTimeout(TUN.checkT); const p = TUN.proc; TUN.proc = null; TUN.url = ''; TUN.state = 'off'; TUN.err = ''; if (p) try { p.kill(); } catch (e) {} }
function installCloudflared() {
  if (process.platform !== 'win32') return false;
  // a visible PowerShell window, so the player can watch winget install it (and answer any prompt)
  exec('start "Install cloudflared" powershell -NoExit -Command "winget install --id Cloudflare.cloudflared --accept-source-agreements --accept-package-agreements; Write-Host; Write-Host Done. Go back to Block Strike and press Get invite link. -ForegroundColor Green"', () => {});
  return true;
}
process.on('exit', stopTunnel);
for (const sig of ['SIGINT', 'SIGTERM', 'SIGHUP']) process.on(sig, () => { stopTunnel(); process.exit(0); });


// ---------- updates: new versions come from a public GitHub repo, so nobody has to download the game again ----------
// latest.json there names the version and each file with its SHA-256. The updater downloads into the data folder and checks
// every file against its hash before using it. A new game page goes live at once (players see "Reload to update"); new
// server code needs a restart, which the game offers as a button. If a release ever needs a new launcher, the game says so
// and links the download instead.
const UPDATE_REPO = process.env.BS_UPDATE_REPO || BS.updateRepo || 'eldcsgodeveloper/blockstrike';
const UPD_DIR = path.join(DATA_DIR, 'updates'), UPD_CFG = path.join(DATA_DIR, 'update-settings.json');
const UPD = { state: 'idle', latest: '', notes: '', err: '', restart: false, needZip: '', checked: 0, auto: true };
try { UPD.auto = JSON.parse(fs.readFileSync(UPD_CFG, 'utf8')).auto !== false; } catch (e) {}
const vnum = v => String(v || '0').split('.').map(n => n | 0).reduce((a, n) => a * 1000 + n, 0);
function getUrl(url, max, cb, hops = 0) {
  const r = (url.startsWith('http:') ? http : https).get(url, { headers: { 'User-Agent': 'BlockStrike/' + VERSION, Accept: url.includes('api.github.com') ? 'application/vnd.github.raw' : '*/*' }, timeout: 20000 }, res => {
    if ([301, 302, 307, 308].includes(res.statusCode) && res.headers.location && hops < 4) { res.resume(); return getUrl(new URL(res.headers.location, url).href, max, cb, hops + 1); }
    if (res.statusCode !== 200) { res.resume(); return cb(new Error('HTTP ' + res.statusCode)); }
    const parts = []; let n = 0;
    res.on('data', c => { n += c.length; if (n > max) { r.destroy(); cb(new Error('too big')); } else parts.push(c); });
    res.on('end', () => { if (n <= max) cb(null, Buffer.concat(parts)); });
  });
  r.on('error', e => cb(e)); r.on('timeout', () => r.destroy(new Error('timed out')));
}
const sha = b => crypto.createHash('sha256').update(b).digest('hex');
function checkUpdates(manual) {
  if (UPD.state === 'checking' || UPD.state === 'downloading' || (UPDATE_REPO.startsWith('REPO_OWNER') && !process.env.BS_UPDATE_BASE)) return;
  UPD.state = 'checking'; UPD.err = '';
  // the API answers with the current file at once; raw.githubusercontent can lag a few minutes behind a release
  if (process.env.BS_UPDATE_BASE) return getUrl(process.env.BS_UPDATE_BASE + 'latest.json', 200000, (e, b) => e ? fail(e) : gotManifest(b, manual)); // for testing a release before it goes out
  getUrl(`https://api.github.com/repos/${UPDATE_REPO}/contents/latest.json?ref=main`, 200000, (e, b) => {
    if (e) return getUrl(`https://raw.githubusercontent.com/${UPDATE_REPO}/main/latest.json?t=${Date.now()}`, 200000, (e2, b2) => e2 ? fail(e2) : gotManifest(b2, manual));
    gotManifest(b, manual);
  });
  function fail(e) { if (/HTTP 404/.test(e && e.message)) { UPD.state = UPD.restart ? 'restart' : 'current'; UPD.checked = Date.now(); return; } // no release published yet
    UPD.state = 'error'; UPD.err = String(e.message || e).slice(0, 120); UPD.checked = Date.now(); if (manual) log('  Update check failed: ' + UPD.err); }
  function gotManifest(buf, manual) {
    let m; try { m = JSON.parse(buf.toString('utf8')); } catch (e) { return fail(new Error('bad latest.json')); }
    UPD.checked = Date.now(); UPD.latest = String(m.version || ''); UPD.notes = String(m.notes || '').slice(0, 600);
    if (!/^\d+\.\d+\.\d+$/.test(UPD.latest) || vnum(UPD.latest) <= vnum(gameVersion)) { UPD.state = UPD.restart ? 'restart' : 'current'; return; }
    if ((m.launcher | 0) > (BS.launcher | 0)) { UPD.state = 'zip'; UPD.needZip = String(m.zip || `https://github.com/${UPDATE_REPO}`); log('  Block Strike ' + UPD.latest + ' needs a fresh download: ' + UPD.needZip); return; }
    if (!UPD.auto && !manual) { UPD.state = 'available'; return; }
    install(m);
  }
  function install(m) {
    UPD.state = 'downloading';
    const dir = path.join(UPD_DIR, m.version), files = Object.entries(m.files || {}).filter(([k, f]) => ['game', 'core'].includes(k) && f && /^[\w./-]+$/.test(f.path || '') && /^[0-9a-f]{64}$/.test(f.sha256 || ''));
    if (!files.some(([k]) => k === 'game')) return fail(new Error('release has no game file'));
    let left = files.length, bad = null; const got = {};
    for (const [k, f] of files) getUrl((process.env.BS_UPDATE_BASE || `https://raw.githubusercontent.com/${UPDATE_REPO}/main/`) + f.path, 40e6, (e, b) => {
      if (!bad && e) bad = e; else if (!bad && sha(b) !== f.sha256) bad = new Error(k + ' file failed its check');
      else got[k] = b;
      if (--left) return;
      if (bad) return fail(bad);
      try {
        fs.mkdirSync(dir, { recursive: true });
        fs.writeFileSync(path.join(dir, 'index.html'), got.game); if (got.core) fs.writeFileSync(path.join(dir, 'core.js'), got.core);
        const inst = { version: m.version, dir, launcher: m.launcher | 0, core: !!got.core, notes: UPD.notes, at: new Date().toISOString() };
        fs.writeFileSync(path.join(UPD_DIR, 'installed.json.tmp'), JSON.stringify(inst, null, 1)); fs.renameSync(path.join(UPD_DIR, 'installed.json.tmp'), path.join(UPD_DIR, 'installed.json'));
      } catch (e) { return fail(e); }
      // the new game page goes live now; new server code waits for a restart
      html = prepHtml(got.game.toString('utf8')); gameVersion = verOf(html) || m.version;
      if (got.core) UPD.restart = true;
      UPD.state = UPD.restart ? 'restart' : 'installed';
      log('  Updated to Block Strike ' + m.version + (UPD.restart ? ' (restart the game to finish)' : '') + '.');
      for (const c of clients.values()) sendTo(c, { t: 'update', v: m.version, restart: UPD.restart });
      // keep the newest two releases on disk
      try { const vs = fs.readdirSync(UPD_DIR).filter(d => /^\d+\.\d+\.\d+$/.test(d)).sort((a, b) => vnum(b) - vnum(a)); for (const d of vs.slice(2)) fs.rmSync(path.join(UPD_DIR, d), { recursive: true, force: true }); } catch (e) {}
    });
  }
}
// restart into the new server code: start a fresh copy on the same port, then close this one
function restartSelf() {
  const args = process.pkg ? process.argv.slice(2) : process.argv.slice(1);
  const env = { ...process.env, BS_PORT: String(port), BS_NO_BROWSER: '1', BS_WAIT_PORT: '1' };
  try { const c = spawn(process.execPath, args, { detached: true, stdio: 'ignore', env, cwd: process.cwd(), windowsHide: false }); c.unref(); } catch (e) { log('  Could not restart: ' + e.message); return false; }
  log('  Restarting into the update...'); stopTunnel(); setTimeout(() => process.exit(0), 300); return true;
}
setTimeout(() => checkUpdates(false), 4000);
setInterval(() => checkUpdates(false), 30 * 60000);


// ---------- the game window: Block Strike in its own Chrome or Edge window without the browser's frame-rate cap ----------
// A normal browser tab only shows as many frames as the screen refreshes. Started with these switches, in a profile of its
// own (so the switches apply even while your normal browser is open), the game can show every frame it draws.
const LAUNCH_CFG = path.join(DATA_DIR, 'launch.json'), LOCAL_SAVE = path.join(DATA_DIR, 'local-save.json');
let launch = { app: false }; try { launch = { ...launch, ...JSON.parse(fs.readFileSync(LAUNCH_CFG, 'utf8')) }; } catch (e) {}
function findBrowser() {
  const c = [];
  if (process.platform === 'win32') {
    const pf = process.env.ProgramFiles || 'C:\\Program Files', pf86 = process.env['ProgramFiles(x86)'] || 'C:\\Program Files (x86)', la = process.env.LOCALAPPDATA || '';
    c.push(['Chrome', path.join(pf, 'Google', 'Chrome', 'Application', 'chrome.exe')], ['Chrome', path.join(pf86, 'Google', 'Chrome', 'Application', 'chrome.exe')], ['Chrome', path.join(la, 'Google', 'Chrome', 'Application', 'chrome.exe')],
      ['Edge', path.join(pf86, 'Microsoft', 'Edge', 'Application', 'msedge.exe')], ['Edge', path.join(pf, 'Microsoft', 'Edge', 'Application', 'msedge.exe')]);
  } else if (process.platform === 'darwin') c.push(['Chrome', '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome'], ['Edge', '/Applications/Microsoft Edge.app/Contents/MacOS/Microsoft Edge']);
  else c.push(['Chrome', '/usr/bin/google-chrome'], ['Chrome', '/usr/bin/google-chrome-stable'], ['Chromium', '/usr/bin/chromium'], ['Chromium', '/usr/bin/chromium-browser'], ['Edge', '/usr/bin/microsoft-edge']);
  for (const [n, f] of c) { try { if (fs.statSync(f).isFile()) return { name: n, exe: f }; } catch (e) {} }
  return null;
}
function openGameWindow(url) {
  const b = findBrowser(); if (!b) return false;
  const args = ['--app=' + url + '/?win=1', '--user-data-dir=' + path.join(DATA_DIR, 'game-window'), '--disable-gpu-vsync', '--disable-frame-rate-limit', '--start-maximized', '--no-first-run', '--no-default-browser-check', '--autoplay-policy=no-user-gesture-required'];
  try { const p = spawn(b.exe, args, { detached: true, stdio: 'ignore' }); p.on('error', () => {}); p.unref(); log('  Opened the game window (' + b.name + ', no frame cap).'); return true; } catch (e) { return false; }
}

const lanAddresses = () => Object.values(os.networkInterfaces()).flat()
  .filter(i => i && i.family === 'IPv4' && !i.internal).map(i => i.address);

let port = START_PORT;
const server = http.createServer((req, res) => {
  const url = (req.url || '/').split('?')[0];
  const send = (code, type, body) => { res.writeHead(code, { 'Content-Type': type, 'Cache-Control': 'no-store', 'X-Content-Type-Options': 'nosniff' }); res.end(body); };
  if (url === '/' || url === '/index.html') return send(200, 'text/html; charset=utf-8', html);
  if (url === '/three.module.js') return send(200, 'application/javascript; charset=utf-8', threeJs);
  if (url === '/api/info') return send(200, 'application/json', JSON.stringify({ version: gameVersion, server: VERSION, port, lan: lanAddresses() }));
  if (url === '/api/launch' || url === '/api/localsave') {
    // both only for the person at this PC
    const local = isLoopback(req.socket.remoteAddress) && !viaProxy(req);
    if (!local) return send(403, 'application/json', '{"ok":false}');
    if (url === '/api/launch' && req.method !== 'POST') { const b = findBrowser(); return send(200, 'application/json', JSON.stringify({ app: !!launch.app, browser: b ? b.name : '' })); }
    if (url === '/api/localsave' && req.method !== 'POST') { let d = null; try { d = JSON.parse(fs.readFileSync(LOCAL_SAVE, 'utf8')); } catch (e) {} return send(200, 'application/json', JSON.stringify({ ok: true, data: d })); }
    let body = '', big = false; req.on('data', c => { body += c; if (body.length > 400000) { big = true; req.destroy(); } });
    req.on('end', () => {
      if (big) return; let j = {}; try { j = JSON.parse(body || '{}'); } catch (e) { return send(400, 'application/json', '{"ok":false}'); }
      if (url === '/api/localsave') {
        if (!j.data || typeof j.data !== 'object' || Array.isArray(j.data)) return send(400, 'application/json', '{"ok":false}');
        try { fs.mkdirSync(DATA_DIR, { recursive: true }); fs.writeFileSync(LOCAL_SAVE + '.tmp', JSON.stringify(j.data)); fs.renameSync(LOCAL_SAVE + '.tmp', LOCAL_SAVE); } catch (e) { return send(500, 'application/json', '{"ok":false}'); }
        return send(200, 'application/json', '{"ok":true}');
      }
      if (j.op === 'set') { launch.app = !!j.app; try { fs.mkdirSync(DATA_DIR, { recursive: true }); fs.writeFileSync(LAUNCH_CFG, JSON.stringify(launch)); } catch (e) {} }
      let opened = false; if (j.op === 'open') opened = openGameWindow('http://localhost:' + port);
      const b = findBrowser(); send(200, 'application/json', JSON.stringify({ app: !!launch.app, browser: b ? b.name : '', opened }));
    });
    return;
  }
  if (url === '/api/update') {
    const local = isLoopback(req.socket.remoteAddress) && !viaProxy(req);
    const status = () => send(200, 'application/json', JSON.stringify({ state: UPD.state, game: gameVersion, server: VERSION, latest: UPD.latest, notes: UPD.notes, err: UPD.err, restart: UPD.restart, zip: UPD.needZip, auto: UPD.auto, repo: !UPDATE_REPO.startsWith('REPO_OWNER'), checked: UPD.checked, local }));
    if (req.method !== 'POST') return status();
    if (!local) return send(403, 'application/json', '{"ok":false}');
    let body = ''; req.on('data', c => { body += c; if (body.length > 2000) req.destroy(); });
    req.on('end', () => {
      let j = {}; try { j = JSON.parse(body || '{}'); } catch (e) {}
      if (j.op === 'check') checkUpdates(true);
      else if (j.op === 'restart' && UPD.restart) { status(); return setTimeout(restartSelf, 200); }
      else if (j.op === 'auto') { UPD.auto = !!j.on; try { fs.mkdirSync(DATA_DIR, { recursive: true }); fs.writeFileSync(UPD_CFG, JSON.stringify({ auto: UPD.auto })); } catch (e) {} }
      status();
    });
    return;
  }
  if (url === '/api/quit' && req.method === 'POST') { // a newer copy starting up asks a leftover one to close. The header keeps web pages from asking
    if (!isLoopback(req.socket.remoteAddress) || viaProxy(req) || req.headers['x-block-strike'] !== '1') return send(403, 'application/json', '{"ok":false}');
    if (clients.size) return send(200, 'application/json', '{"ok":false,"why":"in use"}');
    send(200, 'application/json', '{"ok":true}'); log('  A newer copy started; closing this one.'); return void setTimeout(() => { stopTunnel(); process.exit(0); }, 200);
  }
  if (url === '/api/tunnel') {
    // only the person sitting at this PC can start or stop the link
    const local = isLoopback(req.socket.remoteAddress) && !viaProxy(req);
    const status = () => send(200, 'application/json', JSON.stringify({ state: TUN.state, url: TUN.url, err: TUN.err, tries: TUN.tries, via: TUN.via, bk: BK.state, wait: TUN.since ? Math.round((Date.now() - TUN.since) / 1000) : 0, win: process.platform === 'win32', local }));
    if (req.method !== 'POST') return status();
    if (!local) return send(403, 'application/json', '{"ok":false}');
    let body = ''; req.on('data', c => { body += c; if (body.length > 2000) req.destroy(); });
    req.on('end', () => {
      let j = {}; try { j = JSON.parse(body || '{}'); } catch (e) {}
      if (j.op === 'start') startTunnel(); else if (j.op === 'backup') startBackup(); else if (j.op === 'stop') stopTunnel(); else if (j.op === 'install') { if (!installCloudflared()) return send(200, 'application/json', '{"ok":false}'); TUN.err = 'installing'; }
      status();
    });
    return;
  }
  if (url === '/api/profile' && req.method === 'POST') {
    let body = '', big = false;
    req.on('data', c => { body += c; if (body.length > 400000) { big = true; req.destroy(); } });
    req.on('end', () => {
      if (big) return;
      let j; try { j = JSON.parse(body); } catch (e) { return send(400, 'application/json', '{"ok":false,"why":"bad"}'); }
      const out = profileApi(j || {}, clientAddr(req)), code = out.status || 200; delete out.status;
      send(code, 'application/json', JSON.stringify(out));
    });
    return;
  }
  if (url === '/api/market') {
    if (req.method !== 'POST') return send(200, 'application/json', JSON.stringify({ ok: true, rows: market }));
    let body = ''; req.on('data', c => { body += c; if (body.length > 2000) req.destroy(); });
    req.on('end', () => { let j; try { j = JSON.parse(body); } catch (e) { return send(400, 'application/json', '{"ok":false,"why":"bad"}'); } if (!j || !['box', 'sell', 'cancel', 'buy'].includes(j.op)) return send(400, 'application/json', '{"ok":false,"why":"bad"}'); const out = profileApi({ ...j, market: true }, clientAddr(req)), code = out.status || 200; delete out.status; send(code, 'application/json', JSON.stringify(out)); });
    return;
  }
  if (url === '/api/leaderboard') { // ranked ladder of everyone with a profile on this server who has finished placements
    const rows = Object.values(profiles).filter(p => p.data && (p.data.pl | 0) >= 5).map(p => ({ name: p.name, mmr: p.data.mmr | 0, w: p.data.w | 0, l: p.data.l | 0, peak: p.data.peak | 0 }))
      .sort((a, b) => b.mmr - a.mmr).slice(0, 25);
    // Kill House: each player's best run (furthest wave, then most kills). The host may play without a profile, so their own save counts too.
    const num = (v, m) => Math.min(m, Math.max(0, Math.floor(+v) || 0)), khRow = (name, d) => { const k = d && d.kh, r = k && Array.isArray(k.runs) && k.runs[0]; return r && typeof r === 'object' ? { name: String(name).slice(0, 16), w: num(r.w, 999), k: num(r.k, 9999), all: num(k.kills, 1e7) } : null; };
    const list = Object.values(profiles).map(p => khRow(p.name, p.data)); let own = null; try { own = JSON.parse(fs.readFileSync(LOCAL_SAVE, 'utf8')); } catch (e) {}
    if (own && !profiles[String(own.nm || '').toLowerCase()]) list.push(khRow(own.nm || 'Host', own));
    const kh = list.filter(Boolean).sort((a, b) => b.w - a.w || b.k - a.k).slice(0, 25);
    return send(200, 'application/json', JSON.stringify({ ok: true, rows, kh }));
  }
  send(404, 'text/plain', 'Not found');
});

// ---------- multiplayer relay ----------
const wss = new WebSocketServer({ server, path: '/ws', maxPayload: 64 * 1024 });
wss.on('error', () => {}); // port problems are handled by listen() below
const clients = new Map(); // id -> ws
let nextId = 1, hostId = 0;
const isLoopback = a => ['127.0.0.1', '::1', '::ffff:127.0.0.1'].includes(a);
const sendTo = (ws, o) => { if (ws && ws.readyState === 1) ws.send(JSON.stringify(o)); };

wss.on('connection', (ws, req) => {
  const id = nextId++;
  const local = isLoopback(req.socket.remoteAddress) && !viaProxy(req);
  clients.set(id, ws);
  ws.isAlive = true;
  ws.on('pong', () => { ws.isAlive = true; });
  sendTo(ws, { t: 'welcome', id, canHost: local, hasHost: !!hostId });
  ws.on('message', raw => {
    let m; try { m = JSON.parse(raw); } catch (e) { return; }
    if (!m || typeof m !== 'object') return;
    if (m.t === 'host') {
      // only someone sitting at this PC can host its lobby
      if (!local) return sendTo(ws, { t: 'err', m: 'Only the PC running the server can host.' });
      if (hostId && hostId !== id) return sendTo(ws, { t: 'err', m: 'A lobby is already open on this server.' });
      hostId = id;
      sendTo(ws, { t: 'hosting' });
      for (const [cid, c] of clients) if (cid !== id) sendTo(c, { t: 'lobbyOpen' });
      log('  Lobby opened.');
    } else if (m.t === 'c') {           // player -> host
      if (hostId && id !== hostId) sendTo(clients.get(hostId), { t: 'c', from: id, d: m.d });
    } else if (m.t === 'h' && id === hostId) { // host -> one player or everyone
      const out = JSON.stringify({ t: 'h', d: m.d });
      if (m.to) { const c = clients.get(m.to); if (c && c.readyState === 1) c.send(out); }
      else for (const [cid, c] of clients) if (cid !== hostId && c.readyState === 1) c.send(out);
    }
  });
  ws.on('close', () => {
    clients.delete(id);
    if (id === hostId) {
      hostId = 0;
      for (const c of clients.values()) sendTo(c, { t: 'hostLeft' });
      log('  Lobby closed.');
    } else if (hostId) sendTo(clients.get(hostId), { t: 'leave', id });
  });
});
setInterval(() => { for (const ws of wss.clients) { if (!ws.isAlive) { ws.terminate(); continue; } ws.isAlive = false; ws.ping(); } }, 10000);

function openBrowser(url) {
  if (process.env.BS_NO_BROWSER) return;
  if (launch.app && openGameWindow(url)) return;
  const cmd = process.platform === 'win32' ? `start "" "${url}"` : process.platform === 'darwin' ? `open "${url}"` : `xdg-open "${url}"`;
  exec(cmd, err => { if (err) log('  Could not open your browser automatically. Open ' + url + ' yourself.'); });
}

// Windows can reserve whole port ranges (Hyper-V, WSL, Docker) and games such as Steam titles may use 27015,
// so try a list of ports and finally let Windows pick a free one.
let pi = 0;
// the port is taken: if it's a forgotten copy of this game with nobody in it, ask it to close
function closeLeftover(at) {
  const q = http.get({ host: '127.0.0.1', port: at, path: '/api/info', timeout: 2500 }, x => {
    let d = ''; x.on('data', c => { d += c; if (d.length > 5000) q.destroy(); }); x.on('end', () => {
      let j; try { j = JSON.parse(d); } catch (e) { return; } if (!j || !j.version || !Array.isArray(j.lan)) return;
      const say = ok => log(ok ? '  Closed an older copy of Block Strike (' + j.version + ') left running on port ' + at + '.' : '  Another Block Strike (' + j.version + ') is still running on port ' + at + '. If you don\'t need it, end it in Task Manager.');
      const w = http.request({ host: '127.0.0.1', port: at, path: '/api/quit', method: 'POST', headers: { 'X-Block-Strike': '1' }, timeout: 2500 }, y => { let e = ''; y.on('data', c => { e += c; }); y.on('end', () => say(/"ok":true/.test(e))); }); w.on('error', () => say(false)); w.on('timeout', () => w.destroy()); w.end();
    });
  }); q.on('error', () => {}); q.on('timeout', () => q.destroy());
}
// a copy started by the Restart button has no window to close, so it ends by itself once no game page has been open for five minutes
if (process.env.BS_WAIT_PORT) { let idle = 0; setInterval(() => { idle = clients.size ? 0 : idle + 1; if (idle >= 5) { log('  No game page open: closing.'); stopTunnel(); process.exit(0); } }, Number(process.env.BS_IDLE_MS) || 60000).unref(); }
function listen() {
  port = PORTS[pi];
  const onErr = err => {
    server.removeListener('listening', onOk);
    log('  Port ' + port + ' unavailable (' + err.code + ').'); if (err.code === 'EADDRINUSE' && !process.env.BS_WAIT_PORT) closeLeftover(port);
    if (process.env.BS_WAIT_PORT && pi === 0 && (listen.tries = (listen.tries | 0) + 1) < 25) return setTimeout(listen, 200);
    if (pi < PORTS.length - 1) { pi++; setTimeout(listen, 50); }
    else fatal('no network port could be opened. ' + err.message, err);
  };
  server.once('error', onErr);
  server.once('listening', onOk);
  server.listen(port, '0.0.0.0');
}
function onOk() {
    server.removeAllListeners('error'); server.on('error', err => log('  Server error: ' + err.message));
    port = server.address().port;
    const lan = lanAddresses();
    log('');
    log('  BLOCK STRIKE ' + gameVersion + (BS.fromUpdate ? ' (updated)' : ''));
    log('  ------------------------------------------------------------');
    log('  Play:            http://localhost:' + port);
    if (lan.length) log('  Friends on your network open:  ' + lan.map(a => 'http://' + a + ':' + port).join('   '));
    log('  Over the internet: in the game, open Online > Host a lobby > Get invite link.');
    log('  Player profiles are saved in ' + DATA_DIR);
    log('  Keep this window open while you play. Close it to stop the server.');
    log('  Updates install by themselves (Settings > About in the game).');
    log('');
    openBrowser('http://localhost:' + port);
}
listen();
