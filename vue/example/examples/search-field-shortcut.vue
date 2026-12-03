<script setup lang="ts">
import { useTemplateRef, ref, onMounted, onUnmounted } from "vue";
import { SearchField } from "@liquidui/vue";

const field = useTemplateRef<InstanceType<typeof SearchField>>("field");
const value = ref("");
const onKeyDown = (event: KeyboardEvent) => {
  if (event.key !== "k" || !(event.metaKey || event.ctrlKey)) return;
  event.preventDefault();
  field.value?.element?.focus();
};
onMounted(() => document.addEventListener("keydown", onKeyDown));
onUnmounted(() => document.removeEventListener("keydown", onKeyDown));
</script>

<template>
  <SearchField ref="field" aria-label="Search" aria-keyshortcuts="Meta+K" v-model="value" style="width: 260px">
    <template v-if="!value" #trailing><kbd>⌘K</kbd></template>
  </SearchField>
</template>
