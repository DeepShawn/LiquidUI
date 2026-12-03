<script setup lang="ts">
import { ref, watch } from "vue";
import { isReady, WALLPAPERS, type Scene } from "./wallpaper";

defineOptions({ inheritAttrs: false });
const props = defineProps<{ scene: Scene }>();
const late = ref(false);
const loaded = ref(false);
watch(() => props.scene, (scene) => {
  late.value = scene !== "plain" && !isReady(scene);
  loaded.value = !late.value;
}, { immediate: true });
</script>

<template>
  <div v-if="scene === 'plain'" class="backdrop backdrop-plain" v-bind="$attrs" />
  <template v-else>
    <div v-if="late" class="backdrop" :style="{ backgroundColor: WALLPAPERS[scene].tone }" v-bind="$attrs" />
    <img
      class="backdrop" data-glisse-backdrop="" alt="" draggable="false" decoding="sync"
      :src="WALLPAPERS[scene].src" v-bind="$attrs" @load="loaded = true"
      :style="late ? { opacity: loaded ? 1 : 0, transition: 'opacity 240ms ease' } : undefined"
    />
  </template>
</template>
