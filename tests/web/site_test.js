const assert = require('assert');
const fs = require('fs');
const path = require('path');
const vm = require('vm');

const root = path.resolve(__dirname, '../..');
const catalogPath = path.join(root, 'web', 'catalog.js');
const indexHtml = fs.readFileSync(path.join(root, 'web', 'index.html'), 'utf8');

const sandbox = { window: {} };
vm.runInNewContext(fs.readFileSync(catalogPath, 'utf8'), sandbox);
const catalog = sandbox.window.ZERO_CATALOG;

let checks = 0;
function check(cond, msg) {
  checks++;
  assert.ok(cond, msg);
}

check(Array.isArray(catalog.OS_LIST) && catalog.OS_LIST.length === 3, 'three operating systems listed');
check(Array.isArray(catalog.LANGUAGES) && catalog.LANGUAGES.length >= 8, 'languages listed');
check(Array.isArray(catalog.IMPLEMENTATIONS), 'implementations listed');

const osIds = catalog.OS_LIST.map(o => o.id);
const languageIds = catalog.LANGUAGES.map(l => l.id);
const seenIds = new Set();

for (const impl of catalog.IMPLEMENTATIONS) {
  check(!seenIds.has(impl.id), `unique id: ${impl.id}`);
  seenIds.add(impl.id);
  check(languageIds.includes(impl.language), `valid language: ${impl.id}`);
  check(typeof impl.backend === 'string' && impl.backend.length > 0, `backend name: ${impl.id}`);
  check(typeof impl.summary === 'string' && impl.summary.length > 10, `summary: ${impl.id}`);
  check(Array.isArray(impl.os) && impl.os.length > 0, `supported OSes: ${impl.id}`);
  for (const os of impl.os) {
    check(osIds.includes(os), `known OS ${os} in ${impl.id}`);
    const guide = impl.guide && impl.guide[os];
    check(guide, `guide for ${impl.id} on ${os}`);
    check(Array.isArray(guide.requirements) && guide.requirements.length > 0, `requirements for ${impl.id}/${os}`);
    check(Array.isArray(guide.install), `install array for ${impl.id}/${os}`);
    check(Array.isArray(guide.commands) && guide.commands.length > 0, `commands for ${impl.id}/${os}`);
    check(typeof guide.note === 'string', `note for ${impl.id}/${os}`);
  }

  check(Array.isArray(impl.library) && impl.library.length > 0, `library files for ${impl.id}`);
  for (const lib of impl.library) {
    check(typeof lib.src === 'string' && lib.src.startsWith('src/'), `library src path for ${impl.id}`);
    check(fs.existsSync(path.join(root, lib.src)), `library file exists: ${lib.src}`);
    check(typeof lib.as === 'string' && lib.as.length > 0, `bundle path for ${impl.id}`);
  }
  check(impl.example && typeof impl.example.name === 'string' && impl.example.name.length > 0,
        `example file name for ${impl.id}`);
  check(impl.example && typeof impl.example.code === 'string' && impl.example.code.length > 20,
        `example code for ${impl.id}`);
  check(Array.isArray(impl.extraFiles), `extra files array for ${impl.id}`);
  for (const extra of impl.extraFiles) {
    check(typeof extra.name === 'string' && extra.name.length > 0, `extra file name for ${impl.id}`);
    check(typeof extra.content === 'string' && extra.content.length > 0, `extra file content for ${impl.id}`);
  }

  const bundleNames = new Set([
    ...impl.library.map(l => l.as),
    impl.example.name,
    ...impl.extraFiles.map(f => f.name)
  ]);
  const expectedCount = impl.library.length + 1 + impl.extraFiles.length;
  check(bundleNames.size === expectedCount, `unique bundle file names for ${impl.id}`);
}

// Every language and every OS must be reachable in at least one combination.
for (const lang of languageIds) {
  check(catalog.IMPLEMENTATIONS.some(i => i.language === lang), `language has a backend: ${lang}`);
}
for (const os of osIds) {
  check(catalog.IMPLEMENTATIONS.some(i => i.os.includes(os)), `OS has a backend: ${os}`);
}

// Every language+OS pair the catalog claims must be supported by app filtering.
function implementationsFor(language, os) {
  return catalog.IMPLEMENTATIONS.filter(i => i.language === language && i.os.includes(os));
}
check(implementationsFor('c', 'windows').length >= 4, 'C Windows options');
check(implementationsFor('c', 'linux').length >= 4, 'C Linux options');
check(implementationsFor('c', 'macos').length >= 2, 'C macOS options');
check(implementationsFor('objective-c', 'windows').length === 1 &&
      implementationsFor('objective-c', 'windows')[0].id === 'objc-sdl2',
      'Objective-C has SDL2 backend on Windows');
check(implementationsFor('swift', 'macos').length === 1, 'Swift macOS backend');
check(implementationsFor('javascript', 'macos').length === 2, 'JavaScript macOS backends');

check(indexHtml.includes('id="language"') && indexHtml.includes('id="os"') &&
      indexHtml.includes('id="backend"') && indexHtml.includes('id="result"'),
      'index.html contains selector and result elements');
check((indexHtml.match(/<select/g) || []).length === 1 &&
      indexHtml.includes('<select id="site-language">'),
      'only the website language uses a select');
const pickerStart = indexHtml.indexOf('class="picker"');
const pickerEnd = indexHtml.indexOf('id="picker-hint"');
check(pickerStart !== -1 && pickerEnd > pickerStart &&
      !indexHtml.slice(pickerStart, pickerEnd).includes('<select'),
      'wizard selectors use visible option lists, not dropdowns');
check(fs.existsSync(path.join(root, 'web', 'app.js')), 'app.js exists');
check(fs.existsSync(path.join(root, 'web', 'styles.css')), 'styles.css exists');

// Website translations: 20 locales with complete UI keys.
const i18nBox = { window: {} };
vm.runInNewContext(fs.readFileSync(path.join(root, 'web', 'i18n.js'), 'utf8'), i18nBox);
const i18n = i18nBox.window.ZERO_I18N;
const localeCodes = Object.keys(i18n);
check(localeCodes.length === 20, '20 website locales');
const baseKeys = Object.keys(i18n.en);
for (const code of localeCodes) {
  const table = i18n[code];
  check(typeof table.name === 'string' && table.name.length > 0, `locale name ${code}`);
  check(table.dir === 'ltr' || table.dir === 'rtl', `direction ${code}`);
  for (const key of baseKeys) {
    check(typeof table[key] === 'string' && table[key].length > 0, `i18n key ${code}.${key}`);
  }
  for (const key of ['emptyTitle', 'noBackendHint']) {
    check(table[key].includes('{language}') && table[key].includes('{os}'),
          `placeholders ${code}.${key}`);
  }
}
for (const required of ['en', 'zh', 'hi', 'es', 'fr', 'ar', 'bn', 'ru', 'pt', 'ur',
                        'id', 'de', 'ja', 'mr', 'te', 'tr', 'ta', 'vi', 'ko', 'it']) {
  check(Boolean(i18n[required]), 'required locale ' + required);
}
check(indexHtml.includes('src="i18n.js"'), 'index loads i18n.js');
check(indexHtml.includes('id="site-language"'), 'language selector exists');
check(indexHtml.includes('id="theme-toggle"'), 'dark mode toggle exists');
check(indexHtml.includes('icon-sun') && indexHtml.includes('icon-moon'),
      'theme toggle uses sun and moon SVG icons');
check(i18n.en.darkMode && i18n.en.lightMode, 'theme toggle labels translated');

console.log(`web: ${checks} checks, 0 failed`);
