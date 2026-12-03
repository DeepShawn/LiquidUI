import { forwardRef, type HTMLAttributes, bind } from "./internal/hooks";

import { cx } from "./internal/cx";

export interface SpinnerProps extends HTMLAttributes<HTMLSpanElement> {
  /** How wide it is: 16, 20 or 32 px. */
  size?: "sm" | "md" | "lg";
}

const SPOKES = [0, 1, 2, 3, 4, 5, 6, 7];

/** Spokes that light in turn while something of unknown length goes on, as a macOS spinning progress indicator. */
export const Spinner = /* @__PURE__ */ forwardRef<SpinnerProps, HTMLSpanElement>("LgSpinner", { props: ["size"] }, function Spinner({ size, className, ...props }, ref) {
  return (
    <span
      ref={bind(ref)}
      role="progressbar"
      aria-label={props["aria-labelledby"] ? undefined : "Loading"}
      class={cx("lg-spinner", className)}
      data-size={size}
      {...props}
    >
      {SPOKES.map((spoke) => (
        <span key={spoke} aria-hidden />
      ))}
    </span>
  );
});
