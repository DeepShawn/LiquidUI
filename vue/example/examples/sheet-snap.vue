<script setup lang="ts">
import { ref } from "vue";
import { Button, Sheet } from "@liquidui/vue";

const open = ref(false);
</script>

<template>
  <Button @click="open = true">Open sheet</Button>
  <Sheet aria-label="Places" v-model="open" :snap-points="['148px', '355px', 0.95]">
    <h3 style="margin: 4px 0 12px; font-size: 17px">Places</h3>
    <p
      v-for="(_, index) in 30"
      :key="index"
      style="margin: 0; padding: 10px 0; border-top: 0.5px solid var(--lg-separator)"
    >
      Place {{ index + 1 }}
    </p>
  </Sheet>
</template>
