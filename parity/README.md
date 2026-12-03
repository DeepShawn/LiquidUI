# Compare the React and Vue editions

This browser regression mounts the built React and Vue packages on separate pages. Both render the same fixtures over the original Sonoma wallpaper with the docs site's Geist font and stylesheet. Chromium uses SwiftShader for WebGL2. Both pages receive the same mouse input and the same elapsed time for CSS animations and JavaScript springs.

From the repository root, prepare the packages and test tools with Node.js 24:

```sh
npm ci
npm ci --prefix vue
npm run build
npm run build --prefix vue
npm ci --prefix parity
npm --prefix parity exec -- playwright install --with-deps chromium
npm test --prefix parity
```

Set `CHROMIUM_PATH` to use an existing Chromium executable. Run both library builds again after changing either edition. A mismatch reports its frame and writes both screenshots, a highlighted pixel diff and geometry data to the printed temporary directory.
