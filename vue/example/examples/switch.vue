<script setup lang="ts">
import { ref } from "vue";
import { Switch } from "@liquidui/vue";

const on = ref(true);
</script>

<template>
  <Switch aria-label="Wi-Fi" v-model="on" />
</template>
