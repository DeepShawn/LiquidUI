import { readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import vue from "@vitejs/plugin-vue";
import { defineConfig } from "vite";
import { Features } from "lightningcss";

export default defineConfig({
  base: "./",
  oxc: { jsx: { runtime: "automatic", importSource: "vue" } },
  css: { lightningcss: { exclude: Features.DirSelector } },
  plugins: [
    vue(),
    {
      // Vite's dependency license report excludes the local LiquidUI package.
      name: "liquidui-license",
      generateBundle() {
        this.emitFile({ type: "asset", fileName: "LICENSE.txt", source: readFileSync(new URL("../LICENSE", import.meta.url)) });
      },
    },
  ],
  build: { license: { fileName: "THIRD-PARTY-LICENSES.md" } },
  server: {
    fs: {
      // The two showcases share site CSS, artwork, and icons.
      allow: [
        fileURLToPath(new URL("../", import.meta.url)),
        fileURLToPath(new URL("../../site/src/", import.meta.url)),
        fileURLToPath(new URL("../../site/public/", import.meta.url)),
      ],
    },
  },
});
