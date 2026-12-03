# Compare the React and Vue editions

This browser regression mounts the built React and Vue packages on separate pages. Both render the same fixtures over the original Sonoma wallpaper with the docs site's Geist font and stylesheet. Chromium uses SwiftShader for WebGL2. Both pages receive identical mouse input and 16 ms animation frames. The checks compare screenshots, canvas pixels, element geometry, computed transforms and CSS keyframes at rest and during switch, slider, segment, tab and menu interactions. Each of the 14 sampled frames compares every RGBA pixel. Geometry and animation state are read first. Both pages then perform a style recalculation with an unmatched rule, remove that rule and repaint before the screenshot so Chromium cannot reuse pixels from an earlier frame.

Run both the WebGL2 and fallback checks from the repository root with Node.js 24.

```sh
npm ci
npm ci --prefix vue
npm run build
npm run build --prefix vue
npm ci --prefix parity
npm --prefix parity exec -- playwright install --with-deps chromium
npm test --prefix parity
npm test --prefix parity -- --no-webgl
```

Set `CHROMIUM_PATH` to use an existing Chromium executable. Run both library builds again after changing either edition. A mismatch reports its frame and writes both screenshots, a highlighted pixel diff and geometry data to the printed temporary directory.
