<script setup lang="ts">
import { type CSSProperties } from "vue";
import { Glass } from "@liquidui/vue";

const card: CSSProperties = {
  borderRadius: "24px",
  padding: "16px 18px",
  width: "150px",
  textAlign: "start",
  color: "#fff",
};
</script>

<template>
  <div style="display: flex; flex-wrap: wrap; justify-content: center; gap: 12px">
    <Glass variant="regular" tint="#0088ff" interactive :style="card">
      <strong>Regular, blue</strong>
    </Glass>
    <Glass variant="clear" tint="#0088ff" interactive :style="card">
      <strong>Clear, blue</strong>
    </Glass>
    <Glass variant="clear" tint="#ff375f" interactive :style="card">
      <strong>Clear, pink</strong>
    </Glass>
  </div>
</template>
