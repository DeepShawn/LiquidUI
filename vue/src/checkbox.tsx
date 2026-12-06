import {
  forwardRef,
  useEffect,
  useImperativeHandle,
  useRef,
  type InputHTMLAttributes, bind, useFormReset, useKept } from "./internal/hooks";

import { useControllable } from "./internal/controllable";
import { cx } from "./internal/cx";

export interface CheckboxProps extends Omit<InputHTMLAttributes<HTMLInputElement>, "type" | "checked" | "defaultChecked" | "onChange"> {
  checked?: boolean;
  defaultChecked?: boolean;
  onCheckedChange?: (checked: boolean) => void;
  /** Neither on nor off: some of what it stands for is on. */
  indeterminate?: boolean;
}

/** A box that's ticked or not, as a macOS checkbox. It's the browser's own, so it labels and submits as one. */
export const Checkbox = /* @__PURE__ */ forwardRef<CheckboxProps, HTMLInputElement>("LgCheckbox", { booleans: ["checked", "defaultChecked", "indeterminate"], models: {checked: "onCheckedChange"} }, function Checkbox({ checked: controlled, defaultChecked = false, onCheckedChange, indeterminate = false, className, ...props }, forwardedRef) {
  const ref = useRef<HTMLInputElement>(null);
  useImperativeHandle(forwardedRef, () => ref.current!);
  const [checked, setChecked] = useControllable(controlled, defaultChecked, onCheckedChange);
  const keep = useKept(ref, controlled, "checked");
  useFormReset(ref, checked, defaultChecked, controlled === undefined ? setChecked : undefined);

  useEffect(() => {
    ref.current!.indeterminate = indeterminate;
  }, [indeterminate]);

  return (
    <input
      ref={bind(ref)}
      type="checkbox"
      class={cx("lg-checkbox", className)}
      checked={checked}
      {...props}
      // After the attributes it's given, so a listener among them is called as well rather than in place of this.
      onChange={(event: Event) => {
        props.onChange?.(event);
        setChecked((event.target as HTMLInputElement).checked);
        keep();
      }}
    />
  );
});
