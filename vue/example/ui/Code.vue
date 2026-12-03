<script setup lang="ts">
import { computed, onBeforeUnmount, ref } from "vue";
import { highlight } from "sugar-high";

const props = defineProps<{ code: string; plain?: boolean }>();
const source = computed(() => props.code.trim());
const copied = ref(false);
let timer: ReturnType<typeof setTimeout>;
onBeforeUnmount(() => clearTimeout(timer));

async function copy() {
  try {
    await navigator.clipboard.writeText(source.value);
  } catch {
    return;
  }
  copied.value = true;
  clearTimeout(timer);
  timer = setTimeout(() => { copied.value = false; }, 1200);
}
</script>

<template>
  <div class="code">
    <button type="button" class="code-copy" aria-label="Copy code" @click="copy">{{ copied ? "Copied" : "Copy" }}</button>
    <pre><code v-if="plain">{{ source }}</code><code v-else v-html="highlight(source)" /></pre>
  </div>
</template>
