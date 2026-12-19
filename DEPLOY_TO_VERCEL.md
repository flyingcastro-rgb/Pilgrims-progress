# Publish Pilgrim's Progress for your phone

This is a static HTML game, so it does not need a build step, paid server, or external libraries.

## 1. Put the game on GitHub

1. On a computer or phone browser, sign in to GitHub (create a free account if needed).
2. Create a new repository named `pilgrims-progress-game` and set it to **Public** (or Private if you prefer).
3. Choose **Add file → Upload files**.
4. Upload `index.html`, `README.md`, and this guide from this folder. Make sure `index.html` is at the top level of the repository, not inside another folder.
5. Commit the files.

## 2. Publish it with Vercel

1. Sign in to Vercel using your GitHub account.
2. Choose **Add New → Project**.
3. Import `pilgrims-progress-game`.
4. For Framework Preset, choose **Other**. Leave the Build Command and Output Directory empty; there is no build step.
5. Choose **Deploy**.

Vercel will give you a website address ending in `vercel.app`. Open that address in Safari on your iPhone. You can use Safari's **Share → Add to Home Screen** to make it feel more like an app.

## If Vercel asks for settings

- Framework preset: Other
- Root directory: `./`
- Build command: leave blank
- Output directory: leave blank (or `.` if Vercel requires a value)
- Install command: leave blank

## Updating the game later

Upload the revised `index.html` to the same GitHub repository and commit the change. Vercel automatically republishes it.
