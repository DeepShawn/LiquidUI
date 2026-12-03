import { forwardRef, bind } from "./internal/hooks";

import { Input, inputSpec, type InputProps } from "./input";

export type SearchFieldProps = Omit<InputProps, "type">;

const magnifier = (
  <svg viewBox="0 0 16 16" fill="none" stroke="currentColor" stroke-width={1.2} stroke-linecap="round" aria-hidden>
    <circle cx="7" cy="7.25" r="4.6" />
    <path d="m10.4 10.65 3.1 3.1" />
  </svg>
);

/** An `Input` for searching: a magnifier icon, a "Search" placeholder and, once it has text, a button that clears it. */
export const SearchField = /* @__PURE__ */ forwardRef<SearchFieldProps, HTMLInputElement>("LgSearchField", inputSpec, function SearchField({ icon = magnifier, placeholder = "Search", ...props }, ref) {
  return <Input ref={bind(ref)} type="search" icon={icon} placeholder={placeholder} {...props} />;
});
