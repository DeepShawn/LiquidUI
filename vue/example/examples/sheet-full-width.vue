<script setup lang="ts">
import { ref } from "vue";
import { Button, Sheet, Switch } from "@liquidui/vue";

const open = ref(false);
</script>

<template>
  <Button @click="open = true">Open sheet</Button>
  <Sheet aria-label="Share" v-model="open" full-width>
    <h3 style="margin: 4px 0 6px; font-size: 17px">Share album</h3>
    <p style="margin: 0 0 16px; opacity: 0.7">Anyone with the link can see these photos.</p>
    <label style="display: flex; justify-content: space-between; align-items: center; margin-bottom: 20px">
      Allow comments
      <Switch default-checked />
    </label>
    <div style="display: flex; gap: 8px; justify-content: flex-end">
      <Button @click="open = false">Cancel</Button>
      <Button variant="filled" @click="open = false">Copy link</Button>
    </div>
  </Sheet>
</template>
