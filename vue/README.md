# LiquidUI for Vue 3

`@liquidui/vue` provides LiquidUI's glass surfaces, controls, menus, overlays and navigation components for Vue 3.5. Import the components you need in a Vue single-file component. The original React package is available alongside it. [React edition](../README.md#react-usage)

## Install in a Vue app

In your Vue 3.5 app, install the release tarball.

```sh
npm install https://github.com/DeepShawn/LiquidUI/releases/download/vue-v1.0.3/liquidui-vue-1.0.3.tgz
```

```vue
<script setup lang="ts">
import { ref } from 'vue'
import { Button, Switch } from '@liquidui/vue'

const wifi = ref(true)
</script>

<template>
  <Switch v-model="wifi" aria-label="Wi-Fi" />
  <span>Wi-Fi {{ wifi ? 'on' : 'off' }}</span>
  <Button @click="wifi = true">Enable Wi-Fi</Button>
</template>
```

The package inserts its styles when imported in the browser. To include the stylesheet in server-rendered HTML, import `@liquidui/vue/styles.css` in your app's stylesheet entry.

### Build the package from source

From the root of a LiquidUI checkout, use Node.js 24 and npm to create the installable package.

```sh
cd vue
npm ci
npm pack
```

In your Vue app, install the resulting tarball using its path on your machine.

```sh
npm install /path/to/LiquidUI/vue/liquidui-vue-1.0.3.tgz
```

You can also download the **LiquidUI-vue** artifact from a successful [Build LiquidUI](https://github.com/DeepShawn/LiquidUI/actions/workflows/build.yml) run and install the tarball inside it.

## Bind controls

| Components | Two-way binding | Initial uncontrolled state |
| --- | --- | --- |
| `Switch`, `Checkbox` | `v-model:checked` | `:default-checked="true"` |
| `Input`, `Slider`, `Stepper`, selection controls | `v-model:value` | `:default-value="initial"` |
| `Dialog`, `Modal`, `Sheet` | `v-model:open` | `:default-open="true"` |

Plain `v-model` binds to the primary state in each row. Use the default slot for button text and surface content. Components with an icon prop also accept a named `#icon` slot, for example on `Button`. [All component exports](./src/index.ts)

## Run the Vue showcase

From `vue/`, after `npm ci`, run the showcase against the built package. It includes the same 49 examples as the React showcase, with Vue single-file components in each Code tab.

```sh
npm run build
npm run example:dev
```

Run `npm run example:build` to generate the static site in `example/dist/`. Run `npm run typecheck` and `npm test` to check the library. [Showcase source](./example/)

Both editions build their glass styles from the original stylesheet and share the optical renderer and spring solver. The browser comparison runs the same interactions against the two built packages and checks rendered frames. [Rendering comparison](../parity/README.md)

The Vue components and their original tests come from the MIT-licensed LiquidUI port in TesseraUI. [Upstream source at the imported revision](https://github.com/wd-fz/TesseraUI/tree/e938989a3c8b34344acbfa5de2eb90bca6f1c46b/platforms/web/liquid) · [License](./LICENSE)
