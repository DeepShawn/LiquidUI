<script setup lang="ts">
import Code from "../ui/Code.vue";
import Example from "./Example.vue";
import LensDemo from "./LensDemo.vue";
import Page from "./Page.vue";
import type { Doc } from "./components";

defineProps<{ doc: Doc }>();
</script>

<template>
  <Page :title="doc.title" :lead="doc.lead">
    <section v-for="(example, index) in doc.examples" :key="example.name">
      <h2 v-if="example.title">{{ example.title }}</h2>
      <p v-if="typeof example.text === 'string'">{{ example.text }}</p>
      <p v-else-if="example.text"><component :is="example.text" /></p>
      <LensDemo v-if="example.name === 'glass-lens'" :height="example.height ?? 360" />
      <Example v-else :name="example.name" :scene="example.scene" :without="example.without" :height="example.height" :bleed="example.bleed" />
      <template v-if="index === 0">
        <h2>Usage</h2>
        <Code :code="doc.usage" />
      </template>
    </section>
    <h2>Props</h2>
    <div class="props">
      <table>
        <thead><tr><th>Prop</th><th>Type</th><th>Default</th></tr></thead>
        <tbody>
          <tr v-for="row in doc.props" :key="row.name">
            <td><code>{{ row.name }}</code><p>{{ row.description }}</p></td>
            <td><code>{{ row.type }}</code></td>
            <td><code v-if="row.default">{{ row.default }}</code><template v-else>—</template></td>
          </tr>
        </tbody>
      </table>
    </div>
    <component :is="doc.notes" v-if="doc.notes" />
  </Page>
</template>
