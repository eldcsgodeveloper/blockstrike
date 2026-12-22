// Block Strike — launcher.
// Starts the game server. If the updater has installed a newer version in the data folder, this runs that one; otherwise
// it runs the copy that came in the download. A newer version that crashes on start is skipped from then on, so a bad
// update can never stop the game from opening.
'use strict';
const fs = require('fs');
const path = require('path');
const os = require('os');

const LAUNCHER = 2;                 // bump only when a release needs something new from the launcher itself
const BUNDLED_VERSION = '1.4.0';    // the version inside this download
const UPDATE_REPO = 'eldcsgodeveloper/blockstrike';

const vnum = v => String(v || '0').split('.').map(n => n | 0).reduce((a, n) => a * 1000 + n, 0);
const dataDir = process.platform === 'win32' ? path.join(process.env.APPDATA || os.homedir(), 'BlockStrike')
  : process.platform === 'darwin' ? path.join(os.homedir(), 'Library', 'Application Support', 'BlockStrike') : path.join(os.homedir(), '.local', 'share', 'blockstrike');
const updDir = path.join(dataDir, 'updates'), instFile = path.join(updDir, 'installed.json'), badFile = path.join(updDir, 'bad.json');
const appDir = process.pkg ? path.dirname(process.execPath) : __dirname;

let inst = null, bad = [];
try { bad = JSON.parse(fs.readFileSync(badFile, 'utf8')) || []; } catch (e) {}
try {
  const j = JSON.parse(fs.readFileSync(instFile, 'utf8'));
  if (j && vnum(j.version) > vnum(BUNDLED_VERSION) && (j.launcher | 0) <= LAUNCHER && !bad.includes(j.version) && fs.existsSync(path.join(j.dir, 'index.html'))) inst = j;
} catch (e) {}

const useCore = inst && inst.core && fs.existsSync(path.join(inst.dir, 'core.js'));
global.__BS = {
  ws: require('ws'), launcher: LAUNCHER, appDir, dataDir, updateRepo: UPDATE_REPO,
  bundledPublic: path.join(__dirname, 'public'), bundledVersion: BUNDLED_VERSION,
  version: inst ? inst.version : BUNDLED_VERSION, gameFile: inst ? path.join(inst.dir, 'index.html') : null, fromUpdate: !!inst,
  // an updated server that dies in its first 20 seconds is marked bad, and the next start uses the bundled one
  onCrash: () => { if (useCore && process.uptime() < 20) try { fs.writeFileSync(badFile, JSON.stringify([...bad, inst.version])); } catch (e) {} },
};
if (useCore) {
  try { require(path.join(inst.dir, 'core.js')); return; }
  catch (e) { global.__BS.onCrash(e); console.log('  The update failed to start (' + e.message + '); starting the built-in version.'); }
}
if (inst && !useCore) { require('./core.js'); return; }
Object.assign(global.__BS, { version: BUNDLED_VERSION, gameFile: null, fromUpdate: false });
require('./core.js');
