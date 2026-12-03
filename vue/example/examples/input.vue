<script setup lang="ts">
import { ref } from "vue";
import { Input } from "@liquidui/vue";

const name = ref("");
</script>

<template>
  <Input aria-label="Name" placeholder="Name" v-model="name" style="width: 240px" />
</template>
