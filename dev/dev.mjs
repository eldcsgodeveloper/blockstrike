// Runs the game from dev/pc/public/index.html on http://localhost:27115.
// It uses its own data folder and turns the updater off: the normal server would run a downloaded update instead of your edits.
import path from 'path';
import { fileURLToPath } from 'url';
import { createRequire } from 'module';
const here = path.dirname(fileURLToPath(import.meta.url)), data = path.join(here, '.data');
process.env.APPDATA = data; process.env.HOME = data; process.env.XDG_DATA_HOME = data;
process.env.PORT ||= '27115';
process.env.BS_UPDATE_BASE = 'http://127.0.0.1:9/';
createRequire(import.meta.url)('./pc/server.js');
