<script setup lang="ts">
defineProps<{ title: string; lead: string }>();
</script>

<template>
  <article class="page">
    <header><h1>{{ title }}</h1><p class="lead">{{ lead }}</p></header>
    <slot />
  </article>
</template>
