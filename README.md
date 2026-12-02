https://github.com/user-attachments/assets/a970f7fb-32fb-4275-9726-012861f1c5cf

[Glisse](https://glisse.kelvinzhang.ca) is a faithful implementation of Apple's Liquid Glass for the web.

## Run LiquidUI

LiquidUI packages the interactive Glisse component showcase for browsers, desktops, phones, and tablets. [Open the Web app](https://deepshawn.github.io/LiquidUI/) · [Download LiquidUI](https://github.com/DeepShawn/LiquidUI/releases)

To build locally, install the JavaScript dependencies with Node.js 24 and npm.

```sh
npm ci
npm ci --prefix site
```

| Platform | Command | Output |
| --- | --- | --- |
| Web | `npm run web:build` | Static site in `site/dist/` |
| Windows | `npm run tauri -- build --bundles nsis` | `.exe` installer |
| macOS | `npm run tauri -- build --target universal-apple-darwin --bundles dmg` | `.dmg` for Intel and Apple silicon |
| Linux | `npm run tauri -- build --bundles deb` | `.deb` for Debian and Ubuntu |
| Android | `npm run tauri -- android build --debug --apk` | Debug APK |
| iOS and iPadOS | `npm run tauri -- ios build --no-sign` | Unsigned iPhone and iPad IPA |

Use `npm run web:dev` to preview the Web app. Configure your static host to serve `index.html` for documentation routes such as `/docs/components/button`.

Native builds require Rust and the platform SDKs. Use `npm run tauri -- dev` for desktop development. For the macOS universal installer, run `rustup target add aarch64-apple-darwin x86_64-apple-darwin` first. [Tauri prerequisites](https://v2.tauri.app/start/prerequisites/)

Run `npm run tauri -- android init` or `npm run tauri -- ios init` once on a machine with the corresponding SDK. Tauri generates the Gradle or Xcode project under `src-tauri/gen/`. Start an emulator or simulator with `npm run tauri -- android dev` or `npm run tauri -- ios dev`.

The Apple builds target macOS 13.3+ and iOS or iPadOS 16.4+. Android targets API 24+ with an up-to-date System WebView. Installing on an iPhone or iPad requires signing with your Apple development team and provisioning profile. [Apple signing instructions](https://v2.tauri.app/distribute/sign/ios/)

GitHub Actions builds the Web assets, desktop installers, debug APK, and unsigned iOS and iPadOS IPA. Download development builds from **Artifacts** in the workflow run. [Build LiquidUI](https://github.com/DeepShawn/LiquidUI/actions/workflows/build.yml)

## Usage

Glisse is on [npm](https://www.npmjs.com/package/glisse). To start using the library, install it in your project:

```bash
npm install glisse
```

Then use the components anywhere. Their styles come with them.

```tsx
import { Button, Switch } from "glisse";

function Settings() {
  return (
    <div>
      <Switch aria-label="Wi-Fi" defaultChecked />
      <Button variant="filled">Continue</Button>
    </div>
  );
}
```

## Documentation

See every component, with live examples and code, at [glisse.kelvinzhang.ca](https://glisse.kelvinzhang.ca).

## Agent skill

[`skills/glisse`](skills/glisse) teaches coding agents to use Glisse: which component to reach for, how to compose and theme them, and the mistakes to avoid. Add it to your project with:

```sh
npx skills add 0kzh/glisse
```

## Theming from a design system

Every colour the glass uses is a `--lg-*` custom property, set on `:root` and switched by `data-theme="light"` or `data-theme="dark"`. A design system can set these on the glass or on any ancestor to make Glisse use its own tokens. For example:

```css
.my-glass {
  --lg-glass: var(--brand-surface-glass);
  --lg-drop: color-mix(in srgb, var(--brand-shadow) 10%, transparent);
  --lg-foreground: var(--brand-text);
  --lg-fill: var(--brand-accent);
  --lg-ring: var(--brand-focus);
}
```

[TesseraUI](https://github.com/DeepShawn/TesseraUI) does this. It pins this repository by commit and sets the Glisse variables from its own design tokens. Its navigation bars, tab bars, menus, toasts, popovers, dialogs, sheets and drawers use this glass and keep TesseraUI's layout, corners and interaction. In a TesseraUI page, turn it on with `data-material="liquid-glass"`.

## Docs site

The docs live in `site/`, and run against the library's source:

```sh
npm install            # the library's dependencies, which the site's type check needs too
cd site && npm install
npm run dev            # http://localhost:5199
```

## License

MIT
