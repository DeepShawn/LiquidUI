<script setup lang="ts">
import { Link } from "../router";
import Code from "../ui/Code.vue";
import Page from "./Page.vue";

const buildPackage = `git clone https://github.com/DeepShawn/LiquidUI.git
cd LiquidUI/vue
npm ci
npm pack`;
const example = `<script setup>
import { ref } from "vue";
import { Button, Switch } from "@liquidui/vue";

const wifi = ref(true);
<\/script>

<template>
  <Switch v-model="wifi" aria-label="Wi-Fi" />
  <Button variant="filled">Continue</Button>
</template>`;
</script>

<template>
  <Page title="Installation" lead="Install the Vue edition of LiquidUI and import the components you need. Their styles come with them.">
    <h2>Vue 3</h2>
    <p>Install the release tarball in your Vue app.</p>
    <Code plain code="npm install https://github.com/DeepShawn/LiquidUI/releases/download/vue-v1.0.4/liquidui-vue-1.0.4.tgz" />
    <Code :code="example" />
    <p>Requires Vue 3.5 or later in the Vue 3 series. For server rendering, import <code>@liquidui/vue/styles.css</code> in your app’s stylesheet entry.</p>
    <h2>Build from source</h2>
    <p>Download the <strong>LiquidUI-vue</strong> artifact from a successful <a href="https://github.com/DeepShawn/LiquidUI/actions/workflows/build.yml">build</a>, or create the tarball from source with Node.js 24.</p>
    <Code plain :code="buildPackage" />
    <p>In your Vue app, install the tarball using its path on your machine.</p>
    <Code plain code="npm install /path/to/liquidui-vue-1.0.4.tgz" />
    <h2>React</h2>
    <p>The original React package is available as <code>glisse</code>. <a href="https://deepshawn.github.io/LiquidUI/">React documentation</a></p>
    <h2>Dark mode</h2>
    <p>Glass follows the system's appearance. To set it yourself, put <code>data-theme="light"</code> or <code>data-theme="dark"</code> on any ancestor.</p>
    <Code code='&lt;html data-theme="dark"&gt;' />
    <h2>Agent skill</h2>
    <p>See the <Link href="/docs/skill">agent skill</Link> for guidance on building with Liquid Glass.</p>
  </Page>
</template>
