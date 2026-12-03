import { readFileSync } from "node:fs";
import { dirname, resolve } from "node:path";
import { Features, transform } from "lightningcss";
import { defineConfig } from "rolldown";
import { dts } from "rolldown-plugin-dts";

export default defineConfig({
  input: "src/index.ts",
  external: ["vue", "vue/jsx-runtime"],
  output: { dir: "dist", format: "esm", cleanDir: true },
  plugins: [
    dts(),
    {
      name: "liquid-styles",
      resolveId(id, importer) {
        if (importer && id.endsWith(".css?inline")) return resolve(dirname(importer), id);
      },
      load(id) {
        if (!id.endsWith(".css?inline")) return;
        const filename = id.slice(0, -"?inline".length);
        const source = readFileSync(filename);
        // Match Glisse's browser targets and preserve :dir() for RTL layouts.
        const { code } = transform({
          filename,
          code: source,
          minify: true,
          targets: { safari: 16 << 16, chrome: 111 << 16, firefox: 113 << 16 },
          exclude: Features.DirSelector,
        });
        this.emitFile({ type: "asset", fileName: "styles.css", source });
        return `export default ${JSON.stringify(code.toString())};`;
      },
    },
  ],
});
