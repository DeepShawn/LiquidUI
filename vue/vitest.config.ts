import { defineConfig } from "vitest/config";

export default defineConfig({
  // Vue's JSX: the components are written as render functions in TSX (see tsconfig.json).
  oxc: { jsx: { runtime: "automatic", importSource: "vue" } },
  test: {
    environment: "jsdom",
    setupFiles: ["test/setup.ts"],
    css: { include: [/styles\.css/] },
  },
});
