<script setup lang="ts">
import { Button } from "@liquidui/vue";
</script>

<template>
  <div style="display: flex; gap: 12px; flex-wrap: wrap; justify-content: center">
    <Button>Cancel</Button>
    <Button variant="filled">Continue</Button>
    <Button destructive>Delete</Button>
    <Button tint="#ff9500" variant="filled">Remind me</Button>
  </div>
</template>
