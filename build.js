#!/usr/bin/env node
/**
 * build.js
 * Scans /experiments and generates /site/data.js for offline (file://) and
 * Render Static Site hosting. Zero external dependencies.
 */

const fs = require('fs');
const path = require('path');

const ROOT_DIR = __dirname;
const EXPERIMENTS_DIR = path.join(ROOT_DIR, 'experiments');
const SITE_DIR = path.join(ROOT_DIR, 'site');
const DATA_OUT_PATH = path.join(SITE_DIR, 'data.js');
const SCREENSHOTS_OUT_DIR = path.join(SITE_DIR, 'assets', 'images', 'experiments');

const IMAGE_EXTS = new Set(['.png', '.jpg', '.jpeg', '.gif', '.webp', '.svg']);
const SERVER_EXTS = new Set([
  '.php', '.jsp', '.java', '.class', '.jar', '.cpp', '.cc', '.cxx',
  '.c', '.h', '.hpp', '.py', '.rb', '.go', '.rs', '.cs', '.sql'
]);

const LANG_MAP = {
  '.cpp':  { hljs: 'cpp',        label: 'C++' },
  '.cc':   { hljs: 'cpp',        label: 'C++' },
  '.cxx':  { hljs: 'cpp',        label: 'C++' },
  '.hpp':  { hljs: 'cpp',        label: 'C++ Header' },
  '.h':    { hljs: 'cpp',        label: 'C/C++ Header' },
  '.c':    { hljs: 'c',          label: 'C' },
  '.java': { hljs: 'java',       label: 'Java' },
  '.html': { hljs: 'xml',        label: 'HTML' },
  '.htm':  { hljs: 'xml',        label: 'HTML' },
  '.css':  { hljs: 'css',        label: 'CSS' },
  '.js':   { hljs: 'javascript', label: 'JavaScript' },
  '.mjs':  { hljs: 'javascript', label: 'JavaScript' },
  '.php':  { hljs: 'php',        label: 'PHP' },
  '.jsp':  { hljs: 'xml',        label: 'JSP' },
  '.sql':  { hljs: 'sql',        label: 'SQL' },
  '.py':   { hljs: 'python',     label: 'Python' },
  '.json': { hljs: 'json',       label: 'JSON' },
  '.xml':  { hljs: 'xml',        label: 'XML' },
  '.sh':   { hljs: 'bash',       label: 'Shell' },
  '.md':   { hljs: 'markdown',   label: 'Markdown' },
  '.txt':  { hljs: 'plaintext',  label: 'Text' }
};

function ensureDir(dir) {
  fs.mkdirSync(dir, { recursive: true });
}

function cleanDir(dir) {
  if (fs.existsSync(dir)) {
    fs.rmSync(dir, { recursive: true, force: true });
  }
}

function extractExpNumber(folderName) {
  const match = folderName.match(/(\d+)/);
  return match ? parseInt(match[1], 10) : null;
}

function formatFallbackTitle(folderName) {
  const cleaned = folderName
    .replace(/^exp\d+[-_ ]*/i, '')
    .replace(/[-_]+/g, ' ')
    .trim();
  if (!cleaned) {
    const num = extractExpNumber(folderName);
    return num !== null ? `Experiment ${num}` : folderName;
  }
  return cleaned.replace(/\b\w/g, (c) => c.toUpperCase());
}

function parseAimFile(content, folderName) {
  const lines = content
    .replace(/\r\n/g, '\n')
    .split('\n')
    .map((l) => l.trim())
    .filter(Boolean);

  if (lines.length === 0) {
    return { title: formatFallbackTitle(folderName), aim: '' };
  }

  let first = lines[0].replace(/^(title|aim)\s*:\s*/i, '').trim();
  if (lines.length === 1) {
    const shortTitle = first.length > 85 ? first.slice(0, 82).trim() + '...' : first;
    return { title: shortTitle, aim: first };
  }

  const rest = lines
    .slice(1)
    .map((l) => l.replace(/^aim\s*:\s*/i, '').trim())
    .join('\n');
  return { title: first, aim: rest || first };
}

function walkFiles(dir, baseDir = dir) {
  let results = [];
  const entries = fs.readdirSync(dir, { withFileTypes: true });
  for (const entry of entries) {
    if (entry.name.startsWith('.') || entry.name === 'node_modules') continue;
    const fullPath = path.join(dir, entry.name);
    const relPath = path.relative(baseDir, fullPath).replace(/\\/g, '/');
    if (entry.isDirectory()) {
      results = results.concat(walkFiles(fullPath, baseDir));
    } else if (entry.isFile()) {
      results.push({ fullPath, relPath, name: entry.name });
    }
  }
  return results;
}

function isProbablyText(buffer) {
  const sampleLen = Math.min(buffer.length, 4096);
  for (let i = 0; i < sampleLen; i++) {
    if (buffer[i] === 0) return false;
  }
  return true;
}

/**
 * Builds a self-contained HTML string for client-side preview inside a
 * sandboxed iframe (inlining sibling CSS/JS references so it works on file://).
 */
function buildRunnableHtml(entryFile, codeFiles) {
  let html = entryFile.code;
  const byName = new Map();
  for (const f of codeFiles) {
    byName.set(f.filename, f);
    byName.set(path.posix.basename(f.filename), f);
  }

  // Inline local <link rel="stylesheet" href="...">
  html = html.replace(
    /<link\b[^>]*rel=["']stylesheet["'][^>]*href=["']([^"']+)["'][^>]*>/gi,
    (tag, href) => {
      const clean = href.replace(/^\.\//, '');
      const target = byName.get(clean) || byName.get(path.posix.basename(clean));
      return target ? `<style>\n${target.code}\n</style>` : tag;
    }
  );

  // Inline local <script src="..."></script>
  html = html.replace(
    /<script\b[^>]*src=["']([^"']+)["'][^>]*>\s*<\/script>/gi,
    (tag, src) => {
      const clean = src.replace(/^\.\//, '');
      const target = byName.get(clean) || byName.get(path.posix.basename(clean));
      return target ? `<script>\n${target.code}\n<\/script>` : tag;
    }
  );

  return html;
}

function scanExperiments() {
  if (!fs.existsSync(EXPERIMENTS_DIR)) {
    console.warn('Warning: /experiments directory not found. Generating empty dataset.');
    return [];
  }

  cleanDir(SCREENSHOTS_OUT_DIR);

  const folders = fs
    .readdirSync(EXPERIMENTS_DIR, { withFileTypes: true })
    .filter((d) => d.isDirectory() && !d.name.startsWith('.'))
    .map((d) => d.name);

  folders.sort((a, b) => {
    const na = extractExpNumber(a);
    const nb = extractExpNumber(b);
    if (na !== null && nb !== null && na !== nb) return na - nb;
    if (na !== null && nb === null) return -1;
    if (na === null && nb !== null) return 1;
    return a.localeCompare(b, undefined, { numeric: true, sensitivity: 'base' });
  });

  const experiments = [];

  for (let idx = 0; idx < folders.length; idx++) {
    const folder = folders[idx];
    const expDir = path.join(EXPERIMENTS_DIR, folder);
    const num = extractExpNumber(folder);
    const id = num !== null ? String(num) : folder;

    const allFiles = walkFiles(expDir);
    let title = formatFallbackTitle(folder);
    let aim = '';
    let theory = '';
    const files = [];
    const screenshots = [];

    for (const item of allFiles) {
      const lowerRel = item.relPath.toLowerCase();
      const lowerName = item.name.toLowerCase();
      const ext = path.extname(lowerName);

      if (lowerName === 'aim.txt' || lowerName === 'aim.md') {
        const raw = fs.readFileSync(item.fullPath, 'utf8');
        const parsed = parseAimFile(raw, folder);
        title = parsed.title;
        aim = parsed.aim;
        continue;
      }

      if (lowerName === 'theory.txt' || lowerName === 'theory.md') {
        theory = fs.readFileSync(item.fullPath, 'utf8').replace(/\r\n/g, '\n').trim();
        continue;
      }

      if (IMAGE_EXTS.has(ext)) {
        const destFile = path.join(SCREENSHOTS_OUT_DIR, folder, item.relPath);
        ensureDir(path.dirname(destFile));
        fs.copyFileSync(item.fullPath, destFile);
        screenshots.push({
          name: item.name,
          src: `assets/images/experiments/${folder}/${item.relPath}`
        });
        continue;
      }

      const buf = fs.readFileSync(item.fullPath);
      if (!isProbablyText(buf)) continue;

      const langInfo = LANG_MAP[ext] || {
        hljs: 'plaintext',
        label: ext ? ext.slice(1).toUpperCase() : 'Code'
      };

      files.push({
        filename: item.relPath,
        language: langInfo.hljs,
        languageLabel: langInfo.label,
        ext,
        code: buf.toString('utf8').replace(/\r\n/g, '\n')
      });
    }

    // Sort files cleanly (HTML/server entry first, or alphabetical)
    files.sort((a, b) => a.filename.localeCompare(b.filename));
    screenshots.sort((a, b) => a.name.localeCompare(b.name));

    const hasHtml = files.some((f) => f.ext === '.html' || f.ext === '.htm');
    const hasServer =
      files.some((f) => SERVER_EXTS.has(f.ext)) ||
      files.some((f) => path.posix.basename(f.filename).toLowerCase() === 'pom.xml');

    const isClientRunnable = hasHtml && !hasServer;
    let runnableHtml = null;
    if (isClientRunnable) {
      const entry =
        files.find((f) => path.posix.basename(f.filename).toLowerCase() === 'index.html') ||
        files.find((f) => f.ext === '.html' || f.ext === '.htm');
      if (entry) {
        runnableHtml = buildRunnableHtml(entry, files);
      }
    }

    experiments.push({
      id,
      number: num !== null ? num : idx + 1,
      folder,
      label: num !== null ? `Experiment ${num}` : `Experiment ${idx + 1}`,
      title,
      aim,
      theory,
      isClientRunnable,
      runnableHtml,
      files: files.map(({ ext, ...rest }) => rest),
      screenshots
    });
  }

  return experiments;
}

function main() {
  ensureDir(SITE_DIR);
  const experiments = scanExperiments();
  const payload = {
    generatedAt: new Date().toISOString(),
    experiments
  };

  // Escape </script> so embedding in HTML never breaks script parsing
  const safeJson = JSON.stringify(payload, null, 2).replace(/<\/script/gi, '<\\/script');
  const output = `// Auto-generated by build.js — do not edit manually.\nwindow.LAB_DATA = ${safeJson};\n`;

  fs.writeFileSync(DATA_OUT_PATH, output, 'utf8');
  console.log(`Generated ${DATA_OUT_PATH} with ${experiments.length} experiments.`);

  generateSingleFileOffline(payload);
  generateServiceWorker(payload.generatedAt);
}

function generateSingleFileOffline(payload) {
  const indexPath = path.join(SITE_DIR, 'index.html');
  if (!fs.existsSync(indexPath)) return;

  let html = fs.readFileSync(indexPath, 'utf8');

  // Inline styles.css with embedded base64 woff2 fonts
  let stylesCss = fs.readFileSync(path.join(SITE_DIR, 'assets', 'css', 'styles.css'), 'utf8');
  stylesCss = stylesCss.replace(/url\(['"]?\.\.\/fonts\/([^'")]+)['"]?\)/g, (m, fontFile) => {
    const fontPath = path.join(SITE_DIR, 'assets', 'fonts', fontFile);
    if (!fs.existsSync(fontPath)) return m;
    const b64 = fs.readFileSync(fontPath).toString('base64');
    return `url('data:font/woff2;base64,${b64}')`;
  });

  const hljsDarkCss = fs.readFileSync(path.join(SITE_DIR, 'assets', 'css', 'hljs-dark.min.css'), 'utf8');
  const hljsLightCss = fs.readFileSync(path.join(SITE_DIR, 'assets', 'css', 'hljs-light.min.css'), 'utf8');
  const hljsJs = fs.readFileSync(path.join(SITE_DIR, 'assets', 'js', 'highlight.min.js'), 'utf8');
  const appJs = fs.readFileSync(path.join(SITE_DIR, 'assets', 'js', 'app.js'), 'utf8');

  // Embed any screenshot images as data URIs for standalone single-file portability
  const offlinePayload = JSON.parse(JSON.stringify(payload));
  for (const exp of offlinePayload.experiments) {
    if (!exp.screenshots) continue;
    for (const s of exp.screenshots) {
      const imgPath = path.join(SITE_DIR, s.src);
      if (fs.existsSync(imgPath)) {
        const ext = path.extname(imgPath).toLowerCase().slice(1);
        const mime = ext === 'svg' ? 'image/svg+xml' : `image/${ext === 'jpg' ? 'jpeg' : ext}`;
        s.src = `data:${mime};base64,${fs.readFileSync(imgPath).toString('base64')}`;
      }
    }
  }
  const safeDataJs = `window.LAB_DATA = ${JSON.stringify(offlinePayload).replace(/<\/script/gi, '<\\/script')};`;

  // Remove the Save Offline HTML button inside the offline file itself
  html = html.replace(/<a id="download-offline-btn"[\s\S]*?<\/a>\s*/i, '');

  // Replace stylesheet links with inline <style> tags (use replacer fn to avoid $ patterns)
  html = html.replace(
    /<link rel="stylesheet" href="assets\/css\/styles\.css" \/>/,
    () => `<style>\n${stylesCss}\n</style>`
  );
  html = html.replace(
    /<link id="hljs-dark" rel="stylesheet" href="assets\/css\/hljs-dark\.min\.css" \/>/,
    () => `<style id="hljs-dark">\n${hljsDarkCss}\n</style>`
  );
  html = html.replace(
    /<link id="hljs-light" rel="stylesheet" href="assets\/css\/hljs-light\.min\.css" disabled \/>/,
    () => `<style id="hljs-light" disabled>\n${hljsLightCss}\n</style>`
  );

  // Replace external scripts with inline <script> blocks (use replacer fn to avoid $ patterns)
  html = html.replace(
    /<script src="assets\/js\/highlight\.min\.js"><\/script>/,
    () => `<script>\n${hljsJs}\n<\/script>`
  );
  html = html.replace(
    /<script src="data\.js"><\/script>/,
    () => `<script>\n${safeDataJs}\n<\/script>`
  );
  html = html.replace(
    /<script src="assets\/js\/app\.js"><\/script>/,
    () => `<script>\n${appJs}\n<\/script>`
  );

  const outPath = path.join(SITE_DIR, 'offline.html');
  fs.writeFileSync(outPath, html, 'utf8');
  console.log(`Generated standalone ${outPath} (${(Buffer.byteLength(html, 'utf8') / 1024).toFixed(1)} KB).`);
}

function generateServiceWorker(versionTag) {
  const siteFiles = walkFiles(SITE_DIR)
    .map((f) => './' + f.relPath)
    .filter((rel) => rel !== './sw.js');

  const precacheList = ['./', ...siteFiles];
  const cacheVersion = 'lab-experiments-' + versionTag.replace(/[^0-9a-zA-Z]/g, '');

  const swCode = `// Auto-generated by build.js — enables offline access for hosted HTTPS site.
const CACHE_NAME = ${JSON.stringify(cacheVersion)};
const PRECACHE_URLS = ${JSON.stringify(precacheList, null, 2)};

self.addEventListener('install', (event) => {
  event.waitUntil(
    caches.open(CACHE_NAME)
      .then((cache) => cache.addAll(PRECACHE_URLS))
      .then(() => self.skipWaiting())
  );
});

self.addEventListener('activate', (event) => {
  event.waitUntil(
    caches.keys()
      .then((keys) => Promise.all(keys.filter((k) => k !== CACHE_NAME).map((k) => caches.delete(k))))
      .then(() => self.clients.claim())
  );
});

self.addEventListener('fetch', (event) => {
  if (event.request.method !== 'GET') return;
  event.respondWith(
    caches.match(event.request, { ignoreSearch: true }).then((cached) => {
      if (cached) return cached;
      return fetch(event.request).then((resp) => {
        if (!resp || resp.status !== 200 || resp.type !== 'basic') return resp;
        const copy = resp.clone();
        caches.open(CACHE_NAME).then((cache) => cache.put(event.request, copy));
        return resp;
      }).catch(() => caches.match('./index.html'));
    })
  );
});
`;
  const swPath = path.join(SITE_DIR, 'sw.js');
  fs.writeFileSync(swPath, swCode, 'utf8');
  console.log(`Generated ${swPath} with ${precacheList.length} precached URLs.`);
}

main();
