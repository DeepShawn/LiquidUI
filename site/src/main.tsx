import "@fontsource-variable/geist";
import "@fontsource-variable/geist-mono";
import "./site.css";

import { isTauri } from "@tauri-apps/api/core";
import { openUrl } from "@tauri-apps/plugin-opener";
import { StrictMode } from "react";
import { createRoot } from "react-dom/client";

import { App } from "./app";
import { loadWallpapers } from "./backdrops/wallpaper";

if (isTauri()) {
  document.addEventListener("click", (event) => {
    const link = event.target instanceof Element ? event.target.closest<HTMLAnchorElement>("a[href]") : null;
    if (event.defaultPrevented || link?.protocol !== "https:" || link.origin === location.origin) return;

    event.preventDefault();
    void openUrl(link.href).catch((error: unknown) => console.error("Could not open the link", error));
  });
}

const open = () =>
  createRoot(document.getElementById("root")!).render(
    <StrictMode>
      <App />
    </StrictMode>,
  );

// The page opens with its backdrops in place: it waits for them, already on
// their way since index.html, but not long.
Promise.race([loadWallpapers(), new Promise((resolve) => setTimeout(resolve, 1000))]).then(open, open);
