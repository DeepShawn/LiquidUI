import { isTauri } from "@tauri-apps/api/core";
import { createContext, useContext, useEffect, useState, type AnchorHTMLAttributes, type ReactNode } from "react";

const Path = createContext("/");

export const usePath = () => useContext(Path);

const trim = (path: string) => path.replace(/\/+$/, "") || "/";

// Fragment routes keep Pages and WebViews on the bundled entry point.
const fragmentRoutes = import.meta.env.MODE === "pages" || isTauri();
const routeHref = (path: string) => (fragmentRoutes ? `#${path}` : path);

function currentUrl(): URL {
  if (!fragmentRoutes) return new URL(location.href);
  const route = location.hash.startsWith("#/") ? location.hash.slice(1) : "/";
  return new URL(route, location.href);
}

export function navigate(to: string): void {
  const from = currentUrl();
  const next = new URL(to, from);
  if (trim(next.pathname) === trim(from.pathname) && next.search === from.search && next.hash === from.hash) return;
  history.pushState(null, "", routeHref(to));
  if (!next.hash) scrollTo(0, 0);
  dispatchEvent(new PopStateEvent("popstate"));
}

// Pages that were folded into another: old links to them still land on what they held.
const MOVED: Record<string, string> = { "/docs/backdrops": "/docs/components/glass#backdrops" };

function settle(): URL {
  const url = currentUrl();
  const moved = MOVED[trim(url.pathname)];
  if (!moved) return url;
  history.replaceState(null, "", routeHref(moved));
  return currentUrl();
}

export function Router({ children }: { children: ReactNode }) {
  const [{ pathname, hash }, setUrl] = useState(settle);
  // A link to a section opens at it.
  useEffect(() => {
    if (hash) document.getElementById(hash.slice(1))?.scrollIntoView();
  }, [pathname, hash]);
  useEffect(() => {
    const read = () => setUrl(settle());
    addEventListener("popstate", read);
    return () => removeEventListener("popstate", read);
  }, []);
  return <Path.Provider value={trim(pathname)}>{children}</Path.Provider>;
}

export function Link({ href, onClick, ...props }: AnchorHTMLAttributes<HTMLAnchorElement> & { href: string }) {
  const path = usePath();
  return (
    <a
      href={routeHref(href)}
      aria-current={path === href ? "page" : undefined}
      onClick={(event) => {
        onClick?.(event);
        if (event.defaultPrevented || event.button || event.metaKey || event.ctrlKey || event.shiftKey || event.altKey) return;
        if (props.target === "_blank" || props.download !== undefined) return;
        event.preventDefault();
        navigate(href);
      }}
      {...props}
    />
  );
}
