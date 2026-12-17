(function () {
  'use strict';

  const { RAW_BASE, BLOB_BASE, OS_LIST, LANGUAGES, IMPLEMENTATIONS } = window.ZERO_CATALOG;
  const I18N = window.ZERO_I18N;
  const OS_ORDER = ['windows', 'linux', 'macos'];

  const languageList = document.getElementById('language');
  const osList = document.getElementById('os');
  const backendList = document.getElementById('backend');
  const localeSelect = document.getElementById('site-language');
  const themeToggle = document.getElementById('theme-toggle');
  const pickerHint = document.getElementById('picker-hint');
  const resultEl = document.getElementById('result');
  const toastEl = document.getElementById('toast');

  const requested = new URLSearchParams(window.location.search);
  const state = {
    language: requested.get('language') || 'c',
    os: requested.get('os') || 'windows',
    backend: requested.get('backend') || 'c-wingdi'
  };

  function normalizeLocale(code) {
    if (!code) return null;
    if (I18N[code]) return code;
    var base = String(code).toLowerCase().split('-')[0];
    return I18N[base] ? base : null;
  }

  function storedLocale() {
    try {
      return window.localStorage.getItem('zero-lang');
    } catch (err) {
      return null;
    }
  }

  var currentLocale =
    normalizeLocale(requested.get('lang')) ||
    normalizeLocale(storedLocale()) ||
    normalizeLocale(navigator.language) ||
    'en';

  function t(key, vars) {
    var table = I18N[currentLocale] || I18N.en;
    var text = table[key] !== undefined ? table[key] : I18N.en[key];
    if (vars) {
      Object.keys(vars).forEach(function (name) {
        text = text.replace(new RegExp('\\{' + name + '\\}', 'g'), vars[name]);
      });
    }
    return text;
  }

  function currentTheme() {
    return document.documentElement.getAttribute('data-theme') === 'dark' ? 'dark' : 'light';
  }

  function updateThemeToggleLabel() {
    if (!themeToggle) return;
    var isDark = currentTheme() === 'dark';
    var label = t(isDark ? 'lightMode' : 'darkMode');
    themeToggle.setAttribute('aria-label', label);
    themeToggle.setAttribute('title', label);
    themeToggle.setAttribute('aria-pressed', isDark ? 'true' : 'false');
  }

  function applyTheme(theme) {
    document.documentElement.setAttribute('data-theme', theme);
    try {
      window.localStorage.setItem('zero-theme', theme);
    } catch (err) {
      // Ignore storage restrictions.
    }
    updateThemeToggleLabel();
  }

  function applyStaticTranslations() {
    var table = I18N[currentLocale] || I18N.en;
    document.documentElement.lang = currentLocale;
    document.documentElement.dir = table.dir || 'ltr';
    document.title = t('pageTitle');
    var meta = document.getElementById('meta-description');
    if (meta) meta.setAttribute('content', t('pageDescription'));
    document.querySelectorAll('[data-i18n]').forEach(function (el) {
      var key = el.getAttribute('data-i18n');
      if (el.hasAttribute('data-i18n-html')) {
        el.innerHTML = t(key);
      } else {
        el.textContent = t(key);
      }
    });
    if (localeSelect) localeSelect.value = currentLocale;
    updateThemeToggleLabel();
  }

  function findLanguage(id) {
    return LANGUAGES.find(function (item) { return item.id === id; });
  }

  function findOS(id) {
    return OS_LIST.find(function (item) { return item.id === id; });
  }

  function implementationsFor(language, os) {
    return IMPLEMENTATIONS.filter(function (impl) {
      return impl.language === language && impl.os.indexOf(os) !== -1;
    });
  }

  function escapeHtml(value) {
    return String(value)
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;')
      .replace(/'/g, '&#39;');
  }

  function toast(message) {
    toastEl.textContent = message;
    toastEl.classList.add('show');
    window.clearTimeout(toastEl._timer);
    toastEl._timer = window.setTimeout(function () {
      toastEl.classList.remove('show');
    }, 1600);
  }

  async function copyText(text, button) {
    try {
      if (navigator.clipboard && window.isSecureContext) {
        await navigator.clipboard.writeText(text);
      } else {
        const area = document.createElement('textarea');
        area.value = text;
        area.setAttribute('readonly', '');
        area.style.position = 'fixed';
        area.style.opacity = '0';
        document.body.appendChild(area);
        area.select();
        document.execCommand('copy');
        document.body.removeChild(area);
      }
      const old = button.textContent;
      button.textContent = t('copied');
      toast(t('copiedToast'));
      window.setTimeout(function () { button.textContent = old; }, 1200);
    } catch (err) {
      toast(t('copyFailed'));
    }
  }

  function downloadBlob(blob, filename) {
    const url = URL.createObjectURL(blob);
    const link = document.createElement('a');
    link.href = url;
    link.download = filename;
    document.body.appendChild(link);
    link.click();
    document.body.removeChild(link);
    window.setTimeout(function () { URL.revokeObjectURL(url); }, 1500);
  }

  function renderOptionList(container, items, selectedId, onSelect) {
    container.innerHTML = '';
    items.forEach(function (item) {
      const button = document.createElement('button');
      button.type = 'button';
      button.className = 'option-btn' + (item.id === selectedId ? ' selected' : '');
      button.textContent = item.label;
      button.setAttribute('aria-pressed', item.id === selectedId ? 'true' : 'false');
      button.addEventListener('click', function () {
        if (item.id !== selectedId) onSelect(item.id);
      });
      container.appendChild(button);
    });
  }

  function availableOSFor(language) {
    return OS_ORDER.filter(function (osId) {
      return IMPLEMENTATIONS.some(function (impl) {
        return impl.language === language && impl.os.indexOf(osId) !== -1;
      });
    });
  }

  function ensureValidSelections() {
    const availableOS = availableOSFor(state.language);
    if (availableOS.length && availableOS.indexOf(state.os) === -1) {
      state.os = availableOS[0];
    }
    const impls = implementationsFor(state.language, state.os);
    if (!impls.length) {
      state.backend = '';
    } else if (!impls.some(function (impl) { return impl.id === state.backend; })) {
      state.backend = impls[0].id;
    }
  }

  function updateWizard() {
    renderOptionList(
      languageList,
      LANGUAGES.map(function (item) { return { id: item.id, label: item.name }; }),
      state.language,
      function (id) {
        state.language = id;
        ensureValidSelections();
        updateWizard();
      }
    );

    const osItems = availableOSFor(state.language).map(function (osId) {
      return { id: osId, label: findOS(osId).name };
    });
    renderOptionList(osList, osItems, state.os, function (id) {
      state.os = id;
      ensureValidSelections();
      updateWizard();
    });

    const impls = implementationsFor(state.language, state.os);
    if (!impls.length) {
      backendList.innerHTML = '<span class="option-empty">' + escapeHtml(t('noBackendOption')) + '</span>';
      state.backend = '';
    } else {
      renderOptionList(
        backendList,
        impls.map(function (impl) { return { id: impl.id, label: impl.backend }; }),
        state.backend,
        function (id) {
          state.backend = id;
          updateWizard();
        }
      );
    }

    const impl = impls.find(function (item) { return item.id === state.backend; });
    if (!impl) {
      renderEmpty();
    } else {
      renderImplementation(impl);
    }
  }

  function syncUrl() {
    try {
      const params = new URLSearchParams();
      params.set('language', state.language);
      params.set('os', state.os);
      if (state.backend) params.set('backend', state.backend);
      if (currentLocale !== 'en') params.set('lang', currentLocale);
      history.replaceState(null, '', '?' + params.toString());
    } catch (err) {
      // file:// or restricted environments may not allow history updates.
    }
  }

  function renderEmpty() {
    const lang = findLanguage(state.language);
    const os = findOS(state.os);
    const supported = OS_ORDER.filter(function (osId) {
      return IMPLEMENTATIONS.some(function (impl) {
        return impl.language === state.language && impl.os.indexOf(osId) !== -1;
      });
    });
    pickerHint.hidden = false;
    pickerHint.textContent = t('noBackendHint', { language: lang.name, os: os.name });
    const buttons = supported.map(function (osId) {
      const item = findOS(osId);
      return '<button type="button" data-pick-os="' + osId + '">' + escapeHtml(item.name) + '</button>';
    }).join('');
    resultEl.innerHTML =
      '<div class="empty-state">' +
        '<h2>' + escapeHtml(t('emptyTitle', { language: lang.name, os: os.name })) + '</h2>' +
        '<p>' + escapeHtml(t('emptyBody')) + '</p>' +
        '<div class="empty-options">' + buttons + '</div>' +
      '</div>';
    resultEl.querySelectorAll('[data-pick-os]').forEach(function (button) {
      button.addEventListener('click', function () {
        state.os = button.getAttribute('data-pick-os');
        ensureValidSelections();
        updateWizard();
      });
    });
    syncUrl();
  }

  function fileRowsHtml(impl) {
    return impl.library.map(function (lib) {
      const raw = RAW_BASE + lib.src;
      const blob = BLOB_BASE + lib.src;
      return (
        '<li class="file-row">' +
          '<div class="file-meta">' +
            '<span class="file-name">' + escapeHtml(lib.as) + '</span>' +
            '<span class="src-path">' + escapeHtml(lib.src) + '</span>' +
          '</div>' +
          '<div class="file-actions">' +
            '<a href="' + escapeHtml(raw) + '" download="' + escapeHtml(lib.as.split('/').pop()) + '" target="_blank" rel="noopener">' + escapeHtml(t('download')) + '</a>' +
            '<a href="' + escapeHtml(blob) + '" target="_blank" rel="noopener">GitHub</a>' +
          '</div>' +
        '</li>'
      );
    }).join('');
  }

  function renderImplementation(impl) {
    const lang = findLanguage(impl.language);
    const os = findOS(state.os);
    const guide = impl.guide[state.os];
    if (!guide) {
      renderEmpty();
      return;
    }

    pickerHint.hidden = true;
    pickerHint.textContent = '';

    const requirements = guide.requirements.map(function (item) {
      return '<li>' + escapeHtml(item) + '</li>';
    }).join('');

    const installHtml = guide.install && guide.install.length
      ? '<h4>' + escapeHtml(t('installCommands')) + '</h4>' +
        '<div class="code-wrap">' +
          '<div class="code-topbar">' +
            '<span class="code-label">' + escapeHtml(os.shell) + '</span>' +
            '<div class="code-actions"><button type="button" data-copy="install-code">' + escapeHtml(t('copy')) + '</button></div>' +
          '</div>' +
          '<pre><code id="install-code">' + escapeHtml(guide.install.join('\n')) + '</code></pre>' +
        '</div>'
      : '';

    const commandsText = guide.commands.join('\n');

    resultEl.innerHTML =
      '<div class="summary">' +
        '<h2>' + escapeHtml(lang.name + ' · ' + impl.backend) + '</h2>' +
      '</div>' +

      '<div class="sections">' +
        '<section class="panel">' +
          '<h3><span class="sec-num">1.</span> ' + escapeHtml(t('downloadLibrary')) + '</h3>' +
          '<ul class="file-list">' + fileRowsHtml(impl) + '</ul>' +
        '</section>' +

        '<section class="panel">' +
          '<h3><span class="sec-num">2.</span> ' + escapeHtml(t('exampleOfUse')) + ' <span class="file-label">' + escapeHtml(impl.example.name) + '</span></h3>' +
          '<div class="code-wrap">' +
            '<div class="code-topbar">' +
              '<span class="code-label">' + escapeHtml(impl.example.name) + '</span>' +
              '<div class="code-actions">' +
                '<button type="button" data-copy="example-code">' + escapeHtml(t('copy')) + '</button>' +
                '<button type="button" data-download-example>' + escapeHtml(t('downloadFile')) + '</button>' +
              '</div>' +
            '</div>' +
            '<pre><code id="example-code">' + escapeHtml(impl.example.code) + '</code></pre>' +
          '</div>' +
        '</section>' +

        '<section class="panel">' +
          '<h3><span class="sec-num">3.</span> ' + escapeHtml(t('buildAndRun')) + '</h3>' +
          '<div class="code-wrap">' +
            '<div class="code-topbar">' +
              '<span class="code-label">' + escapeHtml(os.shell) + '</span>' +
              '<div class="code-actions"><button type="button" data-copy="commands-code">' + escapeHtml(t('copy')) + '</button></div>' +
            '</div>' +
            '<pre><code id="commands-code">' + escapeHtml(commandsText) + '</code></pre>' +
          '</div>' +
        '</section>' +

        '<section class="panel">' +
          '<h3><span class="sec-num">4.</span> ' + escapeHtml(t('requirements')) + '</h3>' +
          '<ul class="requirements">' + requirements + '</ul>' +
          installHtml +
        '</section>' +
      '</div>';

    resultEl.querySelectorAll('[data-copy]').forEach(function (button) {
      button.addEventListener('click', function () {
        const target = document.getElementById(button.getAttribute('data-copy'));
        if (target) copyText(target.textContent, button);
      });
    });

    const exampleButton = resultEl.querySelector('[data-download-example]');
    if (exampleButton) {
      exampleButton.addEventListener('click', function () {
        downloadBlob(new Blob([impl.example.code], { type: 'text/plain;charset=utf-8' }), impl.example.name.split('/').pop());
      });
    }

    syncUrl();
  }

  function init() {
    if (!findLanguage(state.language)) state.language = 'c';
    if (!findOS(state.os)) state.os = 'windows';

    if (themeToggle) {
      themeToggle.addEventListener('click', function () {
        applyTheme(currentTheme() === 'dark' ? 'light' : 'dark');
      });
    }

    if (localeSelect) {
      localeSelect.innerHTML = '';
      Object.keys(I18N).forEach(function (code) {
        const option = document.createElement('option');
        option.value = code;
        option.textContent = I18N[code].name;
        localeSelect.appendChild(option);
      });
      localeSelect.value = currentLocale;
      localeSelect.addEventListener('change', function () {
        currentLocale = normalizeLocale(localeSelect.value) || 'en';
        try {
          window.localStorage.setItem('zero-lang', currentLocale);
        } catch (err) {
          // Ignore storage restrictions.
        }
        applyStaticTranslations();
        updateWizard();
      });
    }

    applyStaticTranslations();
    ensureValidSelections();
    updateWizard();
  }

  if (window.document.readyState === 'loading') {
    window.document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();
