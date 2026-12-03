<script setup lang="ts">
import { Glass } from "@liquidui/vue";

const { photo = "/photo.jpg" } = defineProps<{ photo?: string }>();
</script>

<template>
  <div
    style="position: relative; width: min(420px, 100%); aspect-ratio: 16 / 10; border-radius: 20px; overflow: hidden"
  >
    <!-- The picture behind the glass. -->
    <img
      data-glisse-backdrop=""
      :src="photo"
      alt=""
      style="display: block; width: 100%; height: 100%; object-fit: cover"
    />
    <Glass style="position: absolute; inset: auto 16px 16px; padding: 12px 16px; border-radius: 22px">
      <strong>Over a picture</strong>
      <div style="margin-top: 2px; font-size: 12px; opacity: 0.7">Bends in every browser</div>
    </Glass>
  </div>
</template>
