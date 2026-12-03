<script setup lang="ts">
import { computed, ref } from "vue";
import { SegmentedControl } from "@liquidui/vue";
import Backdrop from "../backdrops/Backdrop.vue";
import { loadWallpapers, useShown, wallpaperNames, WALLPAPERS, type Scene, type WallpaperName } from "../backdrops/wallpaper";
import Code from "./Code.vue";

const props = withDefaults(defineProps<{
  code: string; scene?: Scene; without?: WallpaperName[]; height?: number; bleed?: boolean;
}>(), { scene: "sonoma", height: 320 });
const tabs = [{ value: "preview", label: "Preview" }, { value: "code", label: "Code" }];
const tab = ref("preview");
const scenes = computed<Scene[]>(() => [...wallpaperNames.filter((name) => !props.without?.includes(name)), "plain"]);
const selected = ref<Scene>(scenes.value.includes(props.scene) ? props.scene : "plain");
const shown = useShown(() => selected.value);
</script>

<template>
  <figure class="preview">
    <div class="preview-bar">
      <SegmentedControl v-model="tab" aria-label="Show" class="preview-tabs" :items="tabs" />
      <div v-if="tab === 'preview' && !bleed && scenes.length > 1" class="swatches" role="group" aria-label="Backdrop" @pointerenter="loadWallpapers" @focusin="loadWallpapers">
        <button v-for="name in scenes" :key="name" type="button" :aria-pressed="selected === name"
          :aria-label="name === 'plain' ? 'Plain' : WALLPAPERS[name].title"
          :title="name === 'plain' ? 'Plain' : WALLPAPERS[name].title"
          :style="name === 'plain' ? undefined : { backgroundImage: `url(${WALLPAPERS[name].thumb})` }" @click="selected = name" />
      </div>
    </div>
    <div v-if="tab === 'preview' && bleed" class="preview-stage preview-window" :style="{ height: `${height}px` }"><slot /></div>
    <div v-else-if="tab === 'preview'" class="preview-stage" :style="{ height: `${height}px` }" :data-theme="shown === 'plain' ? undefined : 'dark'">
      <Backdrop :scene="shown" />
      <div class="preview-content"><slot /></div>
    </div>
    <Code v-else :code="code" />
  </figure>
</template>
