# ReLoop (Recircuit India) — Vercel-Ready Full Project

## What's Inside
- `index.html` — Responsive frontend wired to `/api/health`, `/api/centres`, and `/api/requests` with `localStorage` persistence so every demo action works on Vercel with zero 404s.
- `api/` — Zero-dependency Vercel Serverless Functions (`health.js`, `centres.js`, `requests.js`, `_data.js`) implementing the 5-signal DSA matching engine.
- `vercel.json` — Vercel deployment configuration.
- `backend/server.c` & `launch.ps1` — Optional local C HTTP server for running the original C DSA microproject locally.

## Deploy to GitHub + Vercel
1. Push this folder to a GitHub repository:
   ```bash
   git init
   git add .
   git commit -m "Deploy ReLoop Recircuit India"
   git branch -M main
   git remote add origin https://github.com/<your-username>/<your-repo>.git
   git push -u origin main
   ```
2. Go to [vercel.com/new](https://vercel.com/new), import the repository, keep all default settings (Framework Preset: **Other**, Root Directory: `./`), and click **Deploy**.
