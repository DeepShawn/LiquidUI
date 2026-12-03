import "@fontsource-variable/geist";
import "@fontsource-variable/geist-mono";
import "../../site/src/site.css";
import { createApp } from "vue";
import App from "./App.vue";
import { loadWallpapers } from "./backdrops/wallpaper";

// Start with the scene decoded, with the original showcase's one-second ceiling.
Promise.race([loadWallpapers(), new Promise((resolve) => setTimeout(resolve, 1000))])
  .then(() => createApp(App).mount("#root"));
