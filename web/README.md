# ZERO website

Static, dependency-free site that lets visitors choose a language + operating system + backend and get:

- the library file(s) and a downloadable ZIP bundle,
- a basic working example,
- compile/run commands,
- requirements and install hints for that OS/language/backend.

Open `index.html` directly, or serve the folder locally:

```sh
python -m http.server 8000
```

Then open <http://localhost:8000>.

The catalog lives in `catalog.js`; page logic is in `app.js` and styling in `styles.css`.
Run `node tests/web/site_test.js` from the repository root to validate catalog entries and library paths.
