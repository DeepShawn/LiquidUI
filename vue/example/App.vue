<script setup lang="ts">
import { computed, onUnmounted, watchEffect } from "vue";
import { SidebarInset, SidebarProvider } from "@liquidui/vue";
import { ROUTES, TRYOUT } from "./pages/pages";
import { Link, path, trackLocation } from "./router";
import Navigation from "./ui/Navigation.vue";
import SiteBar from "./ui/SiteBar.vue";

onUnmounted(trackLocation());
const index = computed(() => ROUTES.findIndex(route => route.path === path.value));
const route = computed(() => ROUTES[index.value] ?? (path.value === TRYOUT.path ? TRYOUT : undefined));
const previous = computed(() => ROUTES[index.value - 1]);
const next = computed(() => ROUTES[index.value + 1]);
watchEffect(() => {
  document.title = path.value === "/" ? "Glisse — Liquid Glass for Vue" : `${route.value?.title ?? "Not found"} — Glisse`;
});
</script>

<template>
  <SidebarProvider class="site" :breakpoint="860" shortcut="/">
    <Navigation />
    <SidebarInset>
      <SiteBar :title="route?.title ?? 'Glisse'" />
      <div :key="path" class="site-page">
        <template v-if="route">
          <component :is="route.render" />
          <footer class="pager">
            <Link v-if="previous" :href="previous.path">← {{ previous.title }}</Link><span v-else />
            <Link v-if="next" :href="next.path">{{ next.title }} →</Link><span v-else />
          </footer>
        </template>
        <article v-else class="page">
          <h1>Not found</h1>
          <p class="lead">There's nothing here. <Link href="/">Back to the docs.</Link></p>
        </article>
      </div>
    </SidebarInset>
  </SidebarProvider>
</template>
