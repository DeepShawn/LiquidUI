import {
  forwardRef,
  useEffect,
  useImperativeHandle,
  useId,
  useRef,
  type ForwardRefExoticComponent,
  type HTMLAttributes,
  type ReactNode,
  type RefAttributes,
} from "react";

import { useControllable } from "./internal/controllable";
import { cx } from "./internal/cx";
import { afterFormReset } from "./internal/form";

export interface RadioGroupItem {
  value: string;
  label: ReactNode;
  disabled?: boolean;
}

export interface RadioGroupProps extends Omit<HTMLAttributes<HTMLDivElement>, "defaultValue" | "onChange"> {
  items: RadioGroupItem[];
  /** The chosen item's `value`, or `null` for none. */
  value?: string | null;
  defaultValue?: string | null;
  onValueChange?: (value: string) => void;
  /** The name its value is submitted under in a form. */
  name?: string;
  disabled?: boolean;
  /** Whether its items run down the page or across it. */
  orientation?: "vertical" | "horizontal";
}

/** A choice of one from a few, as macOS radio buttons. They're the browser's own, so the arrows move the choice and a form submits it. */
export const RadioGroup: ForwardRefExoticComponent<RadioGroupProps & RefAttributes<HTMLDivElement>> = /* @__PURE__ */ forwardRef<
  HTMLDivElement,
  RadioGroupProps
>(function RadioGroup(
  { items, value: controlled, defaultValue = null, onValueChange, name, disabled, orientation = "vertical", className, ...props },
  ref,
) {
  const own = useId();
  const root = useRef<HTMLDivElement>(null);
  useImperativeHandle(ref, () => root.current!, []);
  const [value, setValue] = useControllable(controlled, defaultValue, next => {
    if (next !== null) onValueChange?.(next);
  });
  const latest = useRef({ value, defaultValue, controlled, setValue });
  latest.current = { value, defaultValue, controlled, setValue };
  useEffect(() => {
    const group = root.current!;
    return afterFormReset(group.ownerDocument, () => group.querySelector<HTMLInputElement>("input[type=radio]")?.form, () => {
      const { value, defaultValue, controlled, setValue } = latest.current;
      for (const input of group.querySelectorAll<HTMLInputElement>("input[type=radio]")) input.checked = input.value === value;
      if (controlled === undefined && value !== defaultValue) setValue(defaultValue);
    });
  }, []);

  return (
    <div ref={root} role="radiogroup" aria-orientation={orientation} className={cx("lg-radio-group", className)} data-orientation={orientation} {...props}>
      {items.map((item) => (
        <label key={item.value} className="lg-radio" data-disabled={disabled || item.disabled ? "" : undefined}>
          <input
            type="radio"
            name={name ?? own}
            value={item.value}
            checked={item.value === value}
            disabled={disabled || item.disabled}
            onChange={() => setValue(item.value)}
          />
          <span>{item.label}</span>
        </label>
      ))}
    </div>
  );
});
