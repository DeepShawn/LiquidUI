<script setup lang="ts">
import { computed, h, onMounted, onUnmounted, ref, useTemplateRef } from "vue";
import {
  ScrollArea, SearchField, Sidebar, SidebarContent, SidebarFooter, SidebarGroup, SidebarGroupContent,
  SidebarGroupLabel, SidebarHeader, SidebarMenu, SidebarMenuButton, SidebarMenuItem, SidebarTrigger, useSidebar,
} from "@liquidui/vue";
import art from "../../../site/src/assets/glisse-wordmark.svg?raw";
import { useVersion } from "../version";
import { SECTIONS } from "../pages/pages";
import { Link, path } from "../router";
import { Symbol as DocSymbol, SYMBOL_OF } from "./symbol";

const wordmark = art.replace(/(id="|url\(#|href="#)/g, "$1wordmark-");
const sidebar = useSidebar();
const version = useVersion();
const sought = ref("");
const field = useTemplateRef<InstanceType<typeof SearchField>>("field");
const sections = computed(() => {
  const term = sought.value.trim().toLowerCase();
  return SECTIONS.map(section => ({
    title: section.title,
    pages: section.routes.filter(page => page.title.toLowerCase().includes(term)),
  })).filter(section => section.pages.length);
});
function focusSearch(event: KeyboardEvent) {
  if (event.key !== "/" || event.metaKey || event.ctrlKey || event.altKey || event.defaultPrevented) return;
  if ((event.target as HTMLElement | null)?.closest("input, textarea, select, [contenteditable]")) return;
  event.preventDefault();
  if (sidebar.isMobile) sidebar.setOpenMobile(true);
  else sidebar.setOpen(true);
  requestAnimationFrame(() => field.value?.element?.focus());
}
function blurEmpty(event: KeyboardEvent) {
  if (event.key === "Escape" && !sought.value) (event.currentTarget as HTMLInputElement).blur();
}
onMounted(() => document.addEventListener("keydown", focusSearch));
onUnmounted(() => document.removeEventListener("keydown", focusSearch));
</script>

<template>
  <Sidebar aria-label="Documentation" :value="path">
    <SidebarHeader>
      <div class="site-brand">
        <Link href="/" class="brand" :aria-current="undefined">
          <span class="wordmark" role="img" aria-label="Glisse" v-html="wordmark" />
          <span class="brand-version">{{ version }}</span>
        </Link>
        <SidebarTrigger />
      </div>
      <div class="site-search">
        <SearchField ref="field" v-model="sought" aria-label="Find a page" aria-keyshortcuts="/" placeholder="Search" @keydown="blurEmpty">
          <template v-if="!sought" #trailing><kbd aria-hidden="true">/</kbd></template>
        </SearchField>
      </div>
    </SidebarHeader>
    <ScrollArea bar="var(--site-nav-bar)" foot="var(--site-nav-foot)" class="site-nav">
      <SidebarContent>
        <SidebarGroup v-for="section in sections" :key="section.title">
          <SidebarGroupLabel>{{ section.title }}</SidebarGroupLabel>
          <SidebarGroupContent>
            <SidebarMenu>
              <SidebarMenuItem v-for="page in section.pages" :key="page.path">
                <SidebarMenuButton :value="page.path" :render="h(Link, { href: page.path })">
                  <DocSymbol :name="SYMBOL_OF[page.path] ?? 'book'" />
                  <span>{{ page.title }}</span>
                </SidebarMenuButton>
              </SidebarMenuItem>
            </SidebarMenu>
          </SidebarGroupContent>
        </SidebarGroup>
        <p v-if="!sections.length" class="site-none">No page by that name.</p>
      </SidebarContent>
    </ScrollArea>
    <SidebarFooter>
      <a class="site-credit" href="https://kelvinzhang.com" target="_blank" rel="noopener">By Kelvin Zhang</a>
    </SidebarFooter>
  </Sidebar>
</template>
