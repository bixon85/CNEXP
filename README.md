# Lab Experiments Static Website

A fast, zero-dependency static site for browsing lab experiments and their full source code. Works **100% offline** via `file://` (double-click `site/index.html`) and deploys for free as a **Render Static Site**.

## Features

- Automatically scans `/experiments` (`exp1`, `exp3`, ...) via `node build.js`
- Collapsible sidebar navigation with live search by experiment number or title
- Home card grid with experiment number, title, language badges, and **View Code** links
- Multi-file code tabs with filename, language badge, line numbers, syntax highlighting (`highlight.js` bundled locally), and **Copy code** button
- Optional `aim.txt`, `theory.txt`, and output screenshots support (skipped automatically when absent)
- Sandboxed **Run in Sandbox** iframe preview for client-side HTML/CSS/JS experiments
- Dark/Light theme toggle persisted with `localStorage`
- Hash-based routing (`#/exp/3`) so navigation works seamlessly on `file://` and static hosts

## Project Structure

```text
/experiments        # Source code folders (exp1, exp3, ...)
/site
  index.html        # Entry page (double-click to open offline)
  data.js           # Auto-generated experiment bundle
  /assets           # Local CSS, JS, fonts, highlight.js, screenshots
build.js            # Scans /experiments -> generates site/data.js
render.yaml         # Render Static Site configuration
README.md
```

## Run Locally (Offline)

1. Generate `site/data.js`:
   ```bash
   node build.js
   ```
2. Double-click `site/index.html` in your file explorer (opens over `file://` with zero internet required).

## Deploy for Free on Render

1. Push this repository to **GitHub**.
2. Go to [Render Dashboard](https://dashboard.render.com/) and click **New + > Static Site**.
3. Connect your GitHub repository.
4. Configure the build settings:
   - **Build Command:** `node build.js`
   - **Publish Directory:** `site`
5. Click **Create Static Site** to deploy.

*(Alternatively, Render automatically detects `render.yaml` if you deploy via Blueprint.)*

## Adding a New Experiment Later

1. Create a new folder under `experiments/` (for example, `experiments/exp20/`).
2. Add your source code files (e.g., `program.cpp`), and optionally `aim.txt`, `theory.txt`, or output screenshot images (`.png`/`.jpg`).
3. Regenerate the data bundle:
   ```bash
   node build.js
   ```
4. Commit and push to GitHub — Render will rebuild and publish automatically.
