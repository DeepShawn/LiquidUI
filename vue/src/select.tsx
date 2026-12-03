import {
  forwardRef,
  useImperativeHandle,
  useRef,
  type CSSProperties,
  type SelectHTMLAttributes, bind, useFormReset, useKept } from "./internal/hooks";

import { useControllable } from "./internal/controllable";
import { cx } from "./internal/cx";
import { useRefraction } from "./internal/refraction";

export interface SelectItem {
  value: string;
  label: string;
  disabled?: boolean;
}

export interface SelectProps extends Omit<SelectHTMLAttributes<HTMLSelectElement>, "value" | "defaultValue" | "onChange" | "multiple" | "size"> {
  items: SelectItem[];
  value?: string;
  defaultValue?: string;
  onValueChange?: (value: string) => void;
  style?: CSSProperties;
  /** Its height: `sm` 28, `md` 32 or `lg` 40 px. With none, its own, or the `size` of the Modal it's in. */
  size?: "sm" | "md" | "lg";
}

/**
 * A button of glass that shows one choice and pops up the rest, as a macOS
 * pop-up button. The list is the browser's own, so it's the system's on a
 * phone, and it labels and submits as a select.
 */
export const Select = /* @__PURE__ */ forwardRef<SelectProps, HTMLSelectElement>("LgSelect", { props: ["items", "defaultValue", "style", "size"], booleans: ["disabled"], models: {value: "onValueChange"} }, function Select({ items, value: controlled, defaultValue, onValueChange, size, className, style, ...props }, forwardedRef) {
  const rootRef = useRef<HTMLSpanElement>(null);
  const selectRef = useRef<HTMLSelectElement>(null);
  useImperativeHandle(forwardedRef, () => selectRef.current!);
  useRefraction(rootRef);
  const initial = defaultValue ?? items[0]?.value ?? "";
  const [value, setValue] = useControllable(controlled, initial, onValueChange);
  const keep = useKept(selectRef, controlled);
  useFormReset(selectRef, value, initial, setValue);

  return (
    <span ref={bind(rootRef)} class={cx("lg-glass lg-select", className)} style={style} data-disabled={props.disabled ? "" : undefined} data-size={size}>
      <select
        ref={bind(selectRef)}
        value={value}
        {...props}
        onChange={(event: Event) => {
          props.onChange?.(event);
          setValue((event.target as HTMLSelectElement).value);
          keep();
        }}
      >
        {items.map((item) => (
          <option key={item.value} value={item.value} disabled={item.disabled}>
            {item.label}
          </option>
        ))}
      </select>
      <svg viewBox="0 0 16 16" aria-hidden="true">
        <path d="m5 6.5 3-3 3 3M5 9.5l3 3 3-3" />
      </svg>
    </span>
  );
});
