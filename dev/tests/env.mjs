// Shared paths and browser settings. SOFTWARE_GL=1 for a machine with no GPU; CHROME_PATH to use a specific Chrome.
import path from 'path';
import fs from 'fs';
import { fileURLToPath, pathToFileURL } from 'url';
const dev = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..'), repo = path.resolve(dev, '..'), dir = (...p) => path.join(...p) + path.sep;
export const GAME_URL = pathToFileURL(path.join(dev, 'pc', 'public', 'index.html')).href;
export const THREE_DIR = dir(dev, 'node_modules', 'three'), CHARS_DIR = dir(repo, 'chars'), TEX_DIR = dir(repo, 'tex');
export const LAUNCH = {
  ...(process.env.CHROME_PATH ? { executablePath: process.env.CHROME_PATH } : { channel: 'chrome' }),
  args: process.env.SOFTWARE_GL ? ['--use-gl=angle', '--use-angle=swiftshader', '--enable-unsafe-swiftshader'] : ['--ignore-gpu-blocklist'],
};
export const PC_DIR = path.join(dev, 'pc'), OUT = dir(dev, 'out'); fs.mkdirSync(OUT, { recursive: true });
