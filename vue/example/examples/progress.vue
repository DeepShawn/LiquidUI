<script setup lang="ts">
import { Progress } from "@liquidui/vue";
</script>

<template>
  <div style="display: grid; gap: 20px; width: 280px">
    <Progress aria-label="Uploading" :value="0.4" />
    <Progress aria-label="Connecting" />
  </div>
</template>
