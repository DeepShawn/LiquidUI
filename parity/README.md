# Compare the React and Vue editions

This browser regression mounts the built React and Vue packages on separate pages. Both render the same fixtures over the original Sonoma wallpaper with the docs site's Geist font and stylesheet. Chromium uses SwiftShader for WebGL2. Both pages receive identical input and 16 ms animation frames. The checks compare every RGBA pixel, canvas pixels, geometry, computed transforms and CSS keyframes in 32 sampled frames. The fixtures cover glass press, drag and release, a loading button, switches, sliders, segment and tab selection, menus, and dialog, modal and sheet entry, exit and interrupted closing. The browser paints each frame at its assigned compositor timestamp with partial rasterization disabled.

The checks also compare the package exports and CSS files, edit and reset a form, keep controlled inputs on their owner's values, and use the keyboard after canceling a switch gesture and when opening a context menu.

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

The showcase check visits every production React and Vue route. It compares the sidebar, preview dimensions, backdrops and accessibility trees, checks the native catalogue against the reference, and drives touch navigation, tabs and theme changes at a phone viewport. It compares opened dialogs, modals and sheets and checks where keyboard focus returns when they close.

```sh
npm ci --prefix site
npm run web:build
npm run example:build --prefix vue
npm run test:showcase --prefix parity
```
