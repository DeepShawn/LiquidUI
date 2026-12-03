<script setup lang="ts">
import { ref, watch } from "vue";
import { Button } from "@liquidui/vue";

const saving = ref(false);

watch(saving, (active, _, cleanUp) => {
  if (!active) return;
  const timer = setTimeout(() => {
    saving.value = false;
  }, 2000);
  cleanUp(() => clearTimeout(timer));
});
</script>

<template>
  <Button variant="filled" :loading="saving" @click="saving = true">
    {{ saving ? "Saving…" : "Save" }}
  </Button>
</template>
