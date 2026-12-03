import { ref, watch } from "vue";
import ipad from "../../../site/src/backdrops/ipad.webp";
import ipadThumb from "../../../site/src/backdrops/ipad-thumb.webp?inline";
import sky from "../../../site/src/backdrops/sky.webp";
import skyThumb from "../../../site/src/backdrops/sky-thumb.webp?inline";
import sonoma from "../../../site/src/backdrops/sonoma.webp";
import sonomaThumb from "../../../site/src/backdrops/sonoma-thumb.webp?inline";
import ventura from "../../../site/src/backdrops/ventura.webp";
import venturaThumb from "../../../site/src/backdrops/ventura-thumb.webp?inline";

export const WALLPAPERS = {
  ventura: { title: "Ventura", src: ventura, thumb: venturaThumb, tone: "#ab3714" },
  sonoma: { title: "Sonoma", src: sonoma, thumb: sonomaThumb, tone: "#3f746b" },
  ipad: { title: "iPadOS 26", src: ipad, thumb: ipadThumb, tone: "#136788" },
  sky: { title: "Sky", src: sky, thumb: skyThumb, tone: "#376275" },
};

export type WallpaperName = keyof typeof WALLPAPERS;
export type Scene = WallpaperName | "plain";
export const wallpaperNames = Object.keys(WALLPAPERS) as WallpaperName[];

// Keep decoded images alive so switching scenes can paint the next one immediately.
const ready = new Map<WallpaperName, HTMLImageElement>();
export const isReady = (name: WallpaperName) => ready.has(name);

export async function loadWallpaper(name: WallpaperName): Promise<void> {
  if (isReady(name)) return;
  const picture = new Image();
  picture.decoding = "sync";
  picture.src = WALLPAPERS[name].src;
  await picture.decode().catch(() => {});
  if (picture.naturalWidth) ready.set(name, picture);
}

export function loadWallpapers() {
  return Promise.all(wallpaperNames.map(loadWallpaper));
}

export function useShown(scene: () => Scene) {
  const shown = ref(scene());
  watch(scene, async (next, _, onCleanup) => {
    let current = true;
    onCleanup(() => { current = false; });
    if (next !== "plain") await loadWallpaper(next);
    if (current) shown.value = next;
  }, { immediate: true });
  return shown;
}
