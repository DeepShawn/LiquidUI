import { configDefaults, defineConfig } from "vitest/config";

export default defineConfig({
  test: {
    exclude: [...configDefaults.exclude, "vue/**"],
    environment: "jsdom",
    setupFiles: ["test/setup.ts"],
    css: { include: [/styles\.css/] },
  },
});
