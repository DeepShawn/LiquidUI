<script setup lang="ts">
import TabBarDemo from "../examples/tab-bar.vue";
import code from "../examples/tab-bar.vue?raw";
import Preview from "../ui/Preview.vue";
import LensDemo from "./LensDemo.vue";
</script>

<template>
  <article class="page">
    <header>
      <h1>Introduction</h1>
      <p class="lead">Glisse is Apple's Liquid Glass for the web: Vue components whose glass bends, frosts and lights what's behind it, in Chrome and Safari.</p>
    </header>
    <Preview :code="code" scene="ventura" :without="['sonoma', 'ipad', 'sky']" :height="300"><TabBarDemo /></Preview>
    <LensDemo />
  </article>
</template>
