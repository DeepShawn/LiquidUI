import {
  forwardRef,
  useEffect,
  useRef,
  useId,
  type HTMLAttributes,
  type ReactNode, bind } from "./internal/hooks";

import { nextTick } from "vue";
import { afterFormReset } from "../../src/internal/form";

import { useControllable } from "./internal/controllable";
import { cx } from "./internal/cx";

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
export const RadioGroup = /* @__PURE__ */ forwardRef<RadioGroupProps, HTMLDivElement>("LgRadioGroup", { props: ["items", "defaultValue", "name", "orientation"], booleans: ["disabled"], models: {value: "onValueChange"} }, function RadioGroup(
  { items, value: controlled, defaultValue = null, onValueChange, name, disabled, orientation = "vertical", className, ...props },
  ref,
) {
  const own = useId();
  const [value, setValue] = useControllable(controlled, defaultValue, next => {
    if (next !== null) onValueChange?.(next);
  });
  // Controlled, a press its owner doesn't take is undone, as React does (see useKept).
  const latest = useRef({ value, defaultValue, controlled, setValue });
  latest.current = { value, defaultValue, controlled, setValue };
  const keep = async () => {
    await nextTick();
    for (const input of ref.current?.querySelectorAll<HTMLInputElement>("input[type=radio]") ?? []) {
      input.checked = input.value === latest.current.value;
    }
  };
  useEffect(() => {
    const group = ref.current!;
    return afterFormReset(group.ownerDocument, () => group.querySelector<HTMLInputElement>("input[type=radio]")?.form, () => {
      const { value, defaultValue, controlled, setValue } = latest.current;
      if (controlled === undefined && value !== defaultValue) setValue(defaultValue);
      void keep();
    });
  }, []);

  return (
    <div ref={bind(ref)} role="radiogroup" aria-orientation={orientation} class={cx("lg-radio-group", className)} data-orientation={orientation} {...props}>
      {items.map((item) => (
        <label key={item.value} class="lg-radio" data-disabled={disabled || item.disabled ? "" : undefined}>
          <input
            type="radio"
            name={name ?? own}
            value={item.value}
            checked={item.value === value}
            disabled={disabled || item.disabled}
            onChange={() => {
              setValue(item.value);
              if (controlled !== undefined) void keep();
            }}
          />
          <span>{item.label}</span>
        </label>
      ))}
    </div>
  );
});
