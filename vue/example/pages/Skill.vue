<script setup lang="ts">
import { Link } from "../router";
import Code from "../ui/Code.vue";
import Page from "./Page.vue";
</script>

<template>
  <Page title="Agent skill" lead="Teach your coding agent to build with Liquid Glass or adapt an existing Vue interface.">
    <p>The <a href="https://github.com/DeepShawn/TesseraUI/tree/HEAD/platforms/web/liquid/skill">Vue 3 LiquidUI skill</a> covers component selection, composition, accessibility and theming. It was written for the TesseraUI distribution. For this edition, install the tarball and import components from <code>@liquidui/vue</code>. <Link href="/docs/installation">Installation</Link></p>
    <h2>Convert an existing app</h2>
    <Code plain code="Convert the settings page to Liquid Glass with @liquidui/vue. Keep its labels, keyboard navigation and v-model bindings." />
    <ul>
      <li>Match each control to a LiquidUI component, keeping its state, actions and labels.</li>
      <li>Use the default slot for content and named slots for icons, footers or actions.</li>
      <li>Mark the picture or content behind the glass with <code>data-glisse-backdrop</code> for refraction.</li>
    </ul>
    <h2>Build something new</h2>
    <Code plain code="Build a Vue settings sheet with a slider and two switches using @liquidui/vue." />
    <p>Each component page includes a working example and its Vue source. The <Link href="/docs/theming">theming guide</Link> describes the shared <code>--lg-*</code> properties.</p>
  </Page>
</template>
