(function () {
  'use strict';

  var data = window.LAB_DATA || { experiments: [] };
  var experiments = Array.isArray(data.experiments) ? data.experiments : [];

  var sidebar = document.getElementById('sidebar');
  var backdrop = document.getElementById('sidebar-backdrop');
  var menuToggle = document.getElementById('menu-toggle');
  var sidebarClose = document.getElementById('sidebar-close');
  var sidebarNav = document.getElementById('sidebar-nav');
  var sidebarCount = document.getElementById('sidebar-count');
  var searchInput = document.getElementById('exp-search');
  var searchClear = document.getElementById('search-clear');
  var appContent = document.getElementById('app-content');
  var breadcrumb = document.getElementById('topbar-breadcrumb');
  var themeToggle = document.getElementById('theme-toggle');
  var themeLabel = document.getElementById('theme-label');
  var hljsDark = document.getElementById('hljs-dark');
  var hljsLight = document.getElementById('hljs-light');

  var runnerModal = document.getElementById('runner-modal');
  var runnerTitle = document.getElementById('runner-title');
  var runnerIframe = document.getElementById('runner-iframe');
  var runnerClose = document.getElementById('runner-close');

  var activeFileIndex = 0;

  function escapeHtml(str) {
    return String(str)
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;')
      .replace(/'/g, '&#39;');
  }

  /* Theme management */
  function applyTheme(theme) {
    document.documentElement.setAttribute('data-theme', theme);
    if (theme === 'light') {
      hljsDark.disabled = true;
      hljsLight.disabled = false;
      themeLabel.textContent = 'Dark Mode';
    } else {
      hljsDark.disabled = false;
      hljsLight.disabled = true;
      themeLabel.textContent = 'Light Mode';
    }
    try {
      localStorage.setItem('lab_theme', theme);
    } catch (e) {}
  }

  (function initTheme() {
    var current = document.documentElement.getAttribute('data-theme') || 'dark';
    applyTheme(current);
  })();

  themeToggle.addEventListener('click', function () {
    var current = document.documentElement.getAttribute('data-theme');
    applyTheme(current === 'dark' ? 'light' : 'dark');
  });

  /* Mobile sidebar drawer */
  function openSidebar() {
    sidebar.classList.add('open');
    backdrop.classList.add('open');
    menuToggle.setAttribute('aria-expanded', 'true');
  }

  function closeSidebar() {
    sidebar.classList.remove('open');
    backdrop.classList.remove('open');
    menuToggle.setAttribute('aria-expanded', 'false');
  }

  menuToggle.addEventListener('click', openSidebar);
  sidebarClose.addEventListener('click', closeSidebar);
  backdrop.addEventListener('click', closeSidebar);

  /* Sidebar list + search filter */
  function getActiveExpIdFromHash() {
    var hash = window.location.hash || '#/';
    var match = hash.match(/^#\/exp\/([^/]+)$/);
    return match ? decodeURIComponent(match[1]) : null;
  }

  function renderSidebar() {
    var q = searchInput.value.trim().toLowerCase();
    searchClear.classList.toggle('hidden', q.length === 0);

    var activeId = getActiveExpIdFromHash();
    var filtered = experiments.filter(function (exp) {
      if (!q) return true;
      return (
        exp.label.toLowerCase().indexOf(q) !== -1 ||
        String(exp.number).indexOf(q) !== -1 ||
        exp.id.toLowerCase().indexOf(q) !== -1 ||
        exp.title.toLowerCase().indexOf(q) !== -1
      );
    });

    sidebarCount.textContent =
      filtered.length + (filtered.length === 1 ? ' experiment' : ' experiments');

    if (filtered.length === 0) {
      sidebarNav.innerHTML = '<div class="sidebar-empty">No matching experiments</div>';
      return;
    }

    sidebarNav.innerHTML = filtered
      .map(function (exp) {
        var isActive = activeId === exp.id;
        var countLabel =
          exp.files.length + (exp.files.length === 1 ? ' file' : ' files');
        return (
          '<a href="#/exp/' +
          encodeURIComponent(exp.id) +
          '" class="nav-item' +
          (isActive ? ' active' : '') +
          '">' +
          '<div class="nav-item-top">' +
          '<span class="nav-num">' +
          escapeHtml(exp.label) +
          '</span>' +
          '<span class="nav-file-count">' +
          escapeHtml(countLabel) +
          '</span>' +
          '</div>' +
          '<div class="nav-title">' +
          escapeHtml(exp.title) +
          '</div>' +
          '</a>'
        );
      })
      .join('');
  }

  searchInput.addEventListener('input', renderSidebar);
  searchClear.addEventListener('click', function () {
    searchInput.value = '';
    renderSidebar();
    searchInput.focus();
  });

  /* Clipboard helper with offline file:// fallback */
  function copyText(text, btn) {
    function markCopied() {
      var orig = btn.innerHTML;
      btn.classList.add('copied');
      btn.textContent = 'Copied!';
      setTimeout(function () {
        btn.classList.remove('copied');
        btn.innerHTML = orig;
      }, 1600);
    }

    if (navigator.clipboard && typeof navigator.clipboard.writeText === 'function') {
      navigator.clipboard.writeText(text).then(markCopied).catch(function () {
        fallbackCopy(text, markCopied);
      });
    } else {
      fallbackCopy(text, markCopied);
    }
  }

  function fallbackCopy(text, onSuccess) {
    var ta = document.createElement('textarea');
    ta.value = text;
    ta.setAttribute('readonly', '');
    ta.style.position = 'fixed';
    ta.style.opacity = '0';
    document.body.appendChild(ta);
    ta.select();
    try {
      document.execCommand('copy');
      onSuccess();
    } catch (e) {}
    document.body.removeChild(ta);
  }

  /* Syntax highlighting helper */
  function highlightCode(code, lang) {
    if (window.hljs) {
      try {
        if (lang && window.hljs.getLanguage(lang)) {
          return window.hljs.highlight(code, { language: lang, ignoreIllegals: true }).value;
        }
        return window.hljs.highlightAuto(code).value;
      } catch (e) {}
    }
    return escapeHtml(code);
  }

  function buildLineNumbersHtml(code) {
    var lines = code.split('\n');
    var out = '';
    for (var i = 1; i <= lines.length; i++) {
      out += '<span>' + i + '</span>';
    }
    return out;
  }

  /* Home View */
  function renderHome() {
    document.title = 'Lab Experiments';
    breadcrumb.innerHTML = '<span class="current">All Experiments</span>';

    var totalFiles = experiments.reduce(function (sum, exp) {
      return sum + exp.files.length;
    }, 0);

    var cardsHtml = experiments
      .map(function (exp) {
        var langs = [];
        exp.files.forEach(function (f) {
          if (langs.indexOf(f.languageLabel) === -1) langs.push(f.languageLabel);
        });
        var langTagsHtml = langs
          .map(function (l) {
            return '<span class="lang-tag">' + escapeHtml(l) + '</span>';
          })
          .join('');
        var fileMeta =
          exp.files.length + (exp.files.length === 1 ? ' source file' : ' source files');

        return (
          '<article class="exp-card">' +
          '<div>' +
          '<div class="card-top">' +
          '<span class="exp-badge">' +
          escapeHtml(exp.label) +
          '</span>' +
          '<div class="lang-tags">' +
          langTagsHtml +
          '</div>' +
          '</div>' +
          '<h2 class="card-title">' +
          escapeHtml(exp.title) +
          '</h2>' +
          '<div class="card-meta">' +
          escapeHtml(fileMeta) +
          '</div>' +
          '</div>' +
          '<a class="btn btn-primary" href="#/exp/' +
          encodeURIComponent(exp.id) +
          '">View Code &rarr;</a>' +
          '</article>'
        );
      })
      .join('');

    appContent.innerHTML =
      '<section class="hero">' +
      '<div>' +
      '<h1>Lab Experiments</h1>' +
      '<p>Browse source code, aims, and lab programs offline or online.</p>' +
      '</div>' +
      '<div class="hero-stats">' +
      '<div class="stat-box"><strong>' +
      experiments.length +
      '</strong><span>Experiments</span></div>' +
      '<div class="stat-box"><strong>' +
      totalFiles +
      '</strong><span>Source Files</span></div>' +
      '</div>' +
      '</section>' +
      '<section class="cards-grid">' +
      (cardsHtml || '<p>No experiments found in /experiments.</p>') +
      '</section>';
  }

  /* Experiment Detail View */
  function renderExperiment(expId) {
    var idx = -1;
    for (var i = 0; i < experiments.length; i++) {
      if (experiments[i].id === expId) {
        idx = i;
        break;
      }
    }

    if (idx === -1) {
      appContent.innerHTML =
        '<div class="info-panel"><h2>Not Found</h2><p>Experiment "' +
        escapeHtml(expId) +
        '" was not found. <a href="#/" style="color:var(--accent)">Return home</a>.</p></div>';
      return;
    }

    var exp = experiments[idx];
    var prevExp = idx > 0 ? experiments[idx - 1] : null;
    var nextExp = idx < experiments.length - 1 ? experiments[idx + 1] : null;

    if (activeFileIndex >= exp.files.length) {
      activeFileIndex = 0;
    }

    document.title = exp.label + ' — ' + exp.title;
    breadcrumb.innerHTML =
      '<a href="#/">All Experiments</a><span>/</span><span class="current">' +
      escapeHtml(exp.label) +
      '</span>';

    var headerActions = '';
    if (exp.isClientRunnable && exp.runnableHtml) {
      headerActions =
        '<button id="run-exp-btn" class="btn btn-primary" type="button">Run in Sandbox</button>';
    }

    var aimHtml = exp.aim
      ? '<section class="info-panel"><h2>Aim</h2><p>' + escapeHtml(exp.aim) + '</p></section>'
      : '';

    var theoryHtml = exp.theory
      ? '<section class="info-panel"><h2>Theory</h2><p>' + escapeHtml(exp.theory) + '</p></section>'
      : '';

    var codeSectionHtml = '';
    if (exp.files.length > 0) {
      var activeFile = exp.files[activeFileIndex];
      var tabsHtml = exp.files
        .map(function (f, fIdx) {
          return (
            '<button type="button" class="file-tab' +
            (fIdx === activeFileIndex ? ' active' : '') +
            '" data-file-idx="' +
            fIdx +
            '">' +
            escapeHtml(f.filename) +
            '</button>'
          );
        })
        .join('');

      var highlighted = highlightCode(activeFile.code, activeFile.language);
      var lineNums = buildLineNumbersHtml(activeFile.code);

      codeSectionHtml =
        '<section class="code-section">' +
        '<div class="file-tabs" role="tablist">' +
        tabsHtml +
        '</div>' +
        '<div class="code-toolbar">' +
        '<div class="code-meta">' +
        '<span class="code-filename">' +
        escapeHtml(activeFile.filename) +
        '</span>' +
        '<span class="lang-tag">' +
        escapeHtml(activeFile.languageLabel) +
        '</span>' +
        '</div>' +
        '<button type="button" id="copy-code-btn" class="copy-btn">Copy code</button>' +
        '</div>' +
        '<div class="code-scroll">' +
        '<div class="code-grid">' +
        '<div class="line-numbers" aria-hidden="true">' +
        lineNums +
        '</div>' +
        '<pre class="code-pre"><code class="hljs language-' +
        escapeHtml(activeFile.language) +
        '">' +
        highlighted +
        '</code></pre>' +
        '</div>' +
        '</div>' +
        '</section>';
    } else {
      codeSectionHtml =
        '<div class="info-panel"><h2>Source Code</h2><p>No source code files found in this experiment folder.</p></div>';
    }

    var screenshotsHtml = '';
    if (exp.screenshots && exp.screenshots.length > 0) {
      screenshotsHtml =
        '<section class="screenshots-section">' +
        '<h2>Output Screenshots</h2>' +
        '<div class="screenshots-grid">' +
        exp.screenshots
          .map(function (s) {
            return (
              '<figure class="screenshot-card">' +
              '<img src="' +
              escapeHtml(s.src) +
              '" alt="' +
              escapeHtml(s.name) +
              '" loading="lazy" />' +
              '<figcaption class="screenshot-caption">' +
              escapeHtml(s.name) +
              '</figcaption>' +
              '</figure>'
            );
          })
          .join('') +
        '</div>' +
        '</section>';
    }

    var pagerHtml =
      '<nav class="pager" aria-label="Experiment navigation">' +
      (prevExp
        ? '<a class="pager-btn prev" href="#/exp/' +
          encodeURIComponent(prevExp.id) +
          '"><span class="pager-label">&larr; Previous</span><span class="pager-title">' +
          escapeHtml(prevExp.label + ': ' + prevExp.title) +
          '</span></a>'
        : '<div class="pager-btn prev disabled"><span class="pager-label">&larr; Previous</span><span class="pager-title">Start of list</span></div>') +
      (nextExp
        ? '<a class="pager-btn next" href="#/exp/' +
          encodeURIComponent(nextExp.id) +
          '"><span class="pager-label">Next &rarr;</span><span class="pager-title">' +
          escapeHtml(nextExp.label + ': ' + nextExp.title) +
          '</span></a>'
        : '<div class="pager-btn next disabled"><span class="pager-label">Next &rarr;</span><span class="pager-title">End of list</span></div>') +
      '</nav>';

    appContent.innerHTML =
      '<header class="exp-header">' +
      '<div>' +
      '<span class="exp-badge">' +
      escapeHtml(exp.label) +
      '</span>' +
      '<h1>' +
      escapeHtml(exp.title) +
      '</h1>' +
      '</div>' +
      headerActions +
      '</header>' +
      aimHtml +
      theoryHtml +
      codeSectionHtml +
      screenshotsHtml +
      pagerHtml;

    // Bind file tab switching
    var tabButtons = appContent.querySelectorAll('.file-tab');
    tabButtons.forEach(function (btn) {
      btn.addEventListener('click', function () {
        activeFileIndex = parseInt(btn.getAttribute('data-file-idx'), 10) || 0;
        renderExperiment(expId);
      });
    });

    // Bind copy button
    var copyBtn = document.getElementById('copy-code-btn');
    if (copyBtn && exp.files[activeFileIndex]) {
      copyBtn.addEventListener('click', function () {
        copyText(exp.files[activeFileIndex].code, copyBtn);
      });
    }

    // Bind sandboxed Run button if client-side HTML/CSS/JS
    var runBtn = document.getElementById('run-exp-btn');
    if (runBtn && exp.runnableHtml) {
      runBtn.addEventListener('click', function () {
        runnerTitle.textContent = exp.label + ' — Live Sandbox Preview';
        runnerIframe.srcdoc = exp.runnableHtml;
        runnerModal.classList.remove('hidden');
      });
    }
  }

  runnerClose.addEventListener('click', function () {
    runnerModal.classList.add('hidden');
    runnerIframe.srcdoc = '';
  });
  runnerModal.addEventListener('click', function (e) {
    if (e.target === runnerModal) {
      runnerModal.classList.add('hidden');
      runnerIframe.srcdoc = '';
    }
  });

  /* Hash Router */
  function handleRoute(resetTab) {
    if (resetTab) activeFileIndex = 0;
    closeSidebar();
    renderSidebar();
    var expId = getActiveExpIdFromHash();
    if (expId) {
      renderExperiment(expId);
    } else {
      renderHome();
    }
    window.scrollTo({ top: 0, behavior: 'auto' });
  }

  window.addEventListener('hashchange', function () {
    handleRoute(true);
  });

  handleRoute(true);

  /* Register offline Service Worker only on HTTP(S)/localhost, never on file:// */
  if (
    'serviceWorker' in navigator &&
    (window.location.protocol === 'https:' ||
      window.location.hostname === 'localhost' ||
      window.location.hostname === '127.0.0.1')
  ) {
    window.addEventListener('load', function () {
      navigator.serviceWorker.register('./sw.js').catch(function () {});
    });
  }
})();
