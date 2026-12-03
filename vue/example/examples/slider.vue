<script setup lang="ts">
import { ref } from "vue";
import { Slider } from "@liquidui/vue";

const volume = ref(40);
</script>

<template>
  <Slider aria-label="Volume" v-model="volume" style="width: 260px" />
</template>
