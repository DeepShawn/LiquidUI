<script setup lang="ts">
import { computed, ref, watch, onMounted } from "vue";
import { Glass } from "@liquidui/vue";

const props = withDefaults(defineProps<{
  size?: number; depth?: number; bend?: number; dispersion?: number; zoom?: number; blur?: number;
}>(), { size: 150, depth: 0.55, bend: 1.7, dispersion: 1.4, zoom: 1.29, blur: 0 });

const lens = ref<{ element: HTMLDivElement | null }>();
const held = ref(false);
const lift = ref(0);
const at = ref({ x: 0, y: 0 });
let grab = { x: 0, y: 0 };

// Ease the extra magnification in and out as the lens lifts.
watch(held, (pressed, _, onCleanup) => {
  const to = pressed ? 1 : 0;
  let frame = requestAnimationFrame(function step() {
    lift.value = Math.abs(to - lift.value) < 0.01 ? to : lift.value + (to - lift.value) * 0.18;
    if (lift.value !== to) frame = requestAnimationFrame(step);
  });
  onCleanup(() => cancelAnimationFrame(frame));
});

function move(x: number, y: number) {
  const element = lens.value?.element;
  const stage = element?.offsetParent;
  if (!element || !stage) return;
  const box = element.getBoundingClientRect();
  const room = stage.getBoundingClientRect();
  // Leave room for the lens to grow while it is held.
  const spare = 2 + 0.04 * element.offsetWidth;
  const within = (by: number, low: number, high: number) => Math.min(Math.max(by, Math.min(low, high)), Math.max(low, high));
  at.value = {
    x: at.value.x + within(x - at.value.x, room.left + spare - box.left, room.right - spare - box.right),
    y: at.value.y + within(y - at.value.y, room.top + spare - box.top, room.bottom - spare - box.bottom),
  };
}
const fit = () => move(at.value.x, at.value.y);
watch(() => props.size, fit, { flush: "post" });
onMounted(fit);

function press(event: PointerEvent) {
  (event.currentTarget as Element).setPointerCapture(event.pointerId);
  grab = { x: event.clientX - at.value.x, y: event.clientY - at.value.y };
  held.value = true;
}
function drag(event: PointerEvent) {
  if ((event.currentTarget as Element).hasPointerCapture(event.pointerId)) move(event.clientX - grab.x, event.clientY - grab.y);
}
function key(event: KeyboardEvent) {
  const distance = event.shiftKey ? 40 : 10;
  const moves: Record<string, [number, number]> = {
    ArrowLeft: [-distance, 0], ArrowRight: [distance, 0], ArrowUp: [0, -distance], ArrowDown: [0, distance],
  };
  const delta = moves[event.key];
  if (!delta) return;
  event.preventDefault();
  move(at.value.x + delta[0], at.value.y + delta[1]);
}

const style = computed(() => ({
  width: `${props.size}px`, height: `${props.size}px`, borderRadius: "50%",
  cursor: held.value ? "grabbing" : "grab", touchAction: "none",
  translate: `${at.value.x}px ${at.value.y}px`, scale: held.value ? 1.06 : 1,
  transition: "scale 0.45s cubic-bezier(0.3, 1.4, 0.5, 1)",
  "--lg-glass-depth": props.depth, "--lg-glass-bend": props.bend, "--lg-glass-dispersion": props.dispersion,
  "--lg-glass-zoom": props.zoom + 0.16 * lift.value, "--lg-blur": `${props.blur}px`, "--lg-filter": "saturate(1)",
  "--lg-glass": "rgb(255 255 255 / 0.03)", "--lg-rim-shine": held.value ? 1 : 0.8,
}));
</script>

<template>
  <Glass ref="lens" class="lens" role="img" tabindex="0" aria-label="Lens. Move it with the arrow keys."
    :style="style" @pointerdown="press" @pointermove="drag" @pointerup="held = false" @pointercancel="held = false" @keydown="key" />
</template>
