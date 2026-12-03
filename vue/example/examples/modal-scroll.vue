<script setup lang="ts">
import { ref } from "vue";
import { Button, Modal } from "@liquidui/vue";

const open = ref(false);
</script>

<template>
  <Button @click="open = true">Release notes…</Button>
  <Modal v-model="open" title="Release notes" style="--lg-modal-width: 440px; --lg-modal-height: 420px">
    <template #action><Button @click="open = false">Done</Button></template>
    <p v-for="(_, i) in 12" :key="i" style="margin: 0 0 12px">
      Version 1.{{ 12 - i }}: glass that bends what's behind it, a lens that lifts as it's held, and springs that take
      up where a drag lets go.
    </p>
  </Modal>
</template>
