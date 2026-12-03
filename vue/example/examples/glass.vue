<script setup lang="ts">
import { type CSSProperties } from "vue";
import { Glass } from "@liquidui/vue";

const card: CSSProperties = { borderRadius: "24px", padding: "16px 18px", width: "132px", textAlign: "start" };

const note: CSSProperties = { marginTop: "2px", fontSize: "12px", opacity: 0.7 };
</script>

<template>
  <div style="display: flex; flex-wrap: wrap; justify-content: center; gap: 12px">
    <Glass variant="regular" interactive :style="card">
      <strong>Regular</strong>
      <div :style="note">Frosted</div>
    </Glass>
    <Glass variant="clear" interactive :style="card">
      <strong>Clear</strong>
      <div :style="note">See-through</div>
    </Glass>
    <Glass interactive :style="card">
      <strong>Default</strong>
      <div :style="note">For controls</div>
    </Glass>
  </div>
</template>
