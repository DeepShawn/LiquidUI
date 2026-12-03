<script setup lang="ts">
import { WALLPAPERS } from "../backdrops/wallpaper";
import Captioned from "../examples/backdrop.vue";
import source from "../examples/backdrop.vue?raw";
import Preview from "../ui/Preview.vue";
</script>

<template>
  <h2 id="backdrops">Backdrops</h2>
  <p>Chrome bends whatever is behind the glass. For Safari and Firefox, add <code>data-glisse-backdrop</code> to the image, video or container behind it.</p>
  <Preview :code="source" scene="plain" :without="['ventura', 'sonoma', 'ipad', 'sky']" :height="320">
    <div data-theme="dark" style="display: contents">
      <Captioned :photo="WALLPAPERS.sky.src" />
    </div>
  </Preview>
  <p>Without it, the glass still frosts there but doesn't bend. Images from another site need CORS headers and <code>crossorigin="anonymous"</code>.</p>
</template>
