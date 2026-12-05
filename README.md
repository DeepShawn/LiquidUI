# LiquidUI

Choose the Liquid Glass components for your framework. Each edition has its own package and dependencies.

| Framework | Package | Get started |
| --- | --- | --- |
| React 18+ | `glisse` | [Install from npm](#react-usage) · [React showcase](https://deepshawn.github.io/LiquidUI/) |
| Vue 3.5+ | `@liquidui/vue` | [Install the Vue package](./vue/README.md#install-in-a-vue-app) · [Vue showcase](https://deepshawn.github.io/LiquidUI/vue/) |

The Vue edition comes from [TesseraUI's LiquidUI port](https://github.com/DeepShawn/TesseraUI/tree/HEAD/platforms/web/liquid). Development of the wider cross-platform app continues in [TesseraUI](https://github.com/DeepShawn/TesseraUI/tree/HEAD/apps/tessera).

https://github.com/user-attachments/assets/a970f7fb-32fb-4275-9726-012861f1c5cf

[Glisse](https://glisse.kelvinzhang.ca) is a faithful implementation of Apple's Liquid Glass for the web.

## Native showcase apps

The native showcase uses Android Views, UIKit, AppKit, GTK 3 and Win32. The platform apps share the C++ Liquid Glass renderer, input state and spring curves. They use the same showcase routes, fonts and wallpapers as the Web React edition. [Native source and build instructions](./native/README.md)

| Platform | Build artifact |
| --- | --- |
| Android | Debug APK for arm64, ARMv7 and x86-64 |
| iOS and iPadOS | Unsigned IPA |
| Linux | Debian package |
| Windows | x64 executable ZIP |
| macOS | Universal application ZIP |

Download the native preview packages from GitHub Releases. An iPhone or iPad needs a signed build and provisioning profile. [Native preview downloads](https://github.com/DeepShawn/LiquidUI/releases/tag/native-v0.1.0-preview.1) · [Native CI builds](https://github.com/DeepShawn/LiquidUI/actions/workflows/native.yml)

## Run the React showcase

Use Node.js 24 and npm to install and build the web showcase.

```sh
npm ci
npm ci --prefix site
npm run web:build
```

The static site is in `site/dist/`. Start the local server with `npm run web:dev`. Configure your static host to serve `index.html` for documentation routes such as `/docs/components/button`. [Open the Web app](https://deepshawn.github.io/LiquidUI/)

## React usage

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

## Docs site

The docs live in `site/`, and run against the library's source:

```sh
npm install            # the library's dependencies, which the site's type check needs too
cd site && npm install
npm run dev            # http://localhost:5199
```

## License

MIT
