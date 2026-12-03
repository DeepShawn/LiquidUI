<script setup lang="ts">
import { ref } from "vue";
import { Button, Sheet, Switch } from "@liquidui/vue";

const open = ref(false);
</script>

<template>
  <Button @click="open = true">Open sheet</Button>
  <Sheet title="Share album" close-button v-model="open">
    <template #action><Button variant="filled" @click="open = false">Done</Button></template>
    <p style="margin: 0 0 16px; opacity: 0.7">Anyone with the link can see these photos.</p>
    <label style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 4px">
      Allow comments
      <Switch default-checked />
    </label>
  </Sheet>
</template>
