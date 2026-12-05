import { onMounted, onUnmounted, ref } from "vue";
import { version as bundledVersion } from "../../package.json";

let latest: Promise<string | null> | undefined;

export function useVersion() {
  const version = ref(bundledVersion);
  let active = true;
  onMounted(() => {
    latest ??= fetch("https://registry.npmjs.org/glisse/latest")
      .then(response => response.ok ? response.json() : null)
      .then((metadata: { version?: unknown } | null) => typeof metadata?.version === "string" ? metadata.version : null)
      .catch(() => null);
    void latest.then(value => {
      if (active && value) version.value = value;
    });
  });
  onUnmounted(() => { active = false; });
  return version;
}
