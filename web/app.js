(function () {
  'use strict';

  const { RAW_BASE, BLOB_BASE, OS_LIST, LANGUAGES, IMPLEMENTATIONS } = window.ZERO_CATALOG;
  const OS_ORDER = ['windows', 'linux', 'macos'];

  const languageList = document.getElementById('language');
  const osList = document.getElementById('os');
  const backendList = document.getElementById('backend');
  const pickerHint = document.getElementById('picker-hint');
  const resultEl = document.getElementById('result');
  const toastEl = document.getElementById('toast');

  const requested = new URLSearchParams(window.location.search);
  const state = {
    language: requested.get('language') || 'c',
    os: requested.get('os') || 'windows',
    backend: requested.get('backend') || 'c-wingdi'
  };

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
      button.textContent = 'Copied';
      toast('Copied to clipboard');
      window.setTimeout(function () { button.textContent = old; }, 1200);
    } catch (err) {
      toast('Could not copy automatically');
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
      backendList.innerHTML = '<span class="option-empty">No backend for this combination</span>';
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
    pickerHint.textContent = lang.name + ' has no backend for ' + os.name + '.';
    const buttons = supported.map(function (osId) {
      const item = findOS(osId);
      return '<button type="button" data-pick-os="' + osId + '">' + escapeHtml(item.name) + '</button>';
    }).join('');
    resultEl.innerHTML =
      '<div class="empty-state">' +
        '<h2>No ' + escapeHtml(lang.name) + ' backend for ' + escapeHtml(os.name) + '</h2>' +
        '<p>Choose a supported operating system:</p>' +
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
            '<a href="' + escapeHtml(raw) + '" download="' + escapeHtml(lib.as.split('/').pop()) + '" target="_blank" rel="noopener">Download</a>' +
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
      ? '<h4>Install commands</h4>' +
        '<div class="code-wrap">' +
          '<div class="code-topbar">' +
            '<span class="code-label">' + escapeHtml(os.shell) + '</span>' +
            '<div class="code-actions"><button type="button" data-copy="install-code">Copy</button></div>' +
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
          '<h3><span class="sec-num">1.</span> Download library</h3>' +
          '<ul class="file-list">' + fileRowsHtml(impl) + '</ul>' +
        '</section>' +

        '<section class="panel">' +
          '<h3><span class="sec-num">2.</span> Example of use <span class="file-label">' + escapeHtml(impl.example.name) + '</span></h3>' +
          '<div class="code-wrap">' +
            '<div class="code-topbar">' +
              '<span class="code-label">' + escapeHtml(impl.example.name) + '</span>' +
              '<div class="code-actions">' +
                '<button type="button" data-copy="example-code">Copy</button>' +
                '<button type="button" data-download-example>Download file</button>' +
              '</div>' +
            '</div>' +
            '<pre><code id="example-code">' + escapeHtml(impl.example.code) + '</code></pre>' +
          '</div>' +
        '</section>' +

        '<section class="panel">' +
          '<h3><span class="sec-num">3.</span> How to build and run</h3>' +
          '<div class="code-wrap">' +
            '<div class="code-topbar">' +
              '<span class="code-label">' + escapeHtml(os.shell) + '</span>' +
              '<div class="code-actions"><button type="button" data-copy="commands-code">Copy</button></div>' +
            '</div>' +
            '<pre><code id="commands-code">' + escapeHtml(commandsText) + '</code></pre>' +
          '</div>' +
        '</section>' +

        '<section class="panel">' +
          '<h3><span class="sec-num">4.</span> Requirements</h3>' +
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
    ensureValidSelections();
    updateWizard();
  }

  if (window.document.readyState === 'loading') {
    window.document.addEventListener('DOMContentLoaded', init);
  } else {
    init();
  }
})();
