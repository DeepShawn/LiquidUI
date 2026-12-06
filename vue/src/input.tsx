import {
  forwardRef,
  useImperativeHandle,
  useRef,
  type InputHTMLAttributes,
  type ReactNode, bind, useFormReset, useKept } from "./internal/hooks";

import { useControllable } from "./internal/controllable";
import { cx } from "./internal/cx";
import { useRefraction } from "./internal/refraction";

export interface InputProps extends Omit<InputHTMLAttributes<HTMLInputElement>, "value" | "defaultValue" | "onChange" | "size"> {
  value?: string;
  defaultValue?: string;
  onValueChange?: (value: string) => void;
  /** Shown before the text, such as a person or envelope glyph. */
  icon?: ReactNode;
  /** Shown after the text, at the field's far end: the key that brings the caret to it, a unit, a button. */
  trailing?: ReactNode;
  /** Whether it has a button that clears it, once it has text. A search field does unless this is `false`. */
  clearable?: boolean;
  /** Its height: `sm` 28, `md` 32 or `lg` 40 px. With none, its own, or the `size` of the Modal it's in. */
  size?: "sm" | "md" | "lg";
}

export const inputSpec = {
  props: ["defaultValue", "icon", "trailing", "size"],
  booleans: ["clearable", "disabled"],
  models: { value: "onValueChange" },
};

export const Input = /* @__PURE__ */ forwardRef<InputProps, HTMLInputElement>("LgInput", inputSpec, function Input(
  { value: valueProp, defaultValue = "", onValueChange, icon, trailing, clearable, size, className, style, ...props },
  forwardedRef,
) {
  const rootRef = useRef<HTMLDivElement>(null);
  const inputRef = useRef<HTMLInputElement>(null);
  const [value, setValue] = useControllable(valueProp, defaultValue, onValueChange);
  const keep = useKept(inputRef, valueProp);
  useFormReset(inputRef, value, defaultValue, valueProp === undefined ? setValue : undefined);
  const pressed = useRef(false);
  useImperativeHandle(forwardedRef, () => inputRef.current!);
  useRefraction(rootRef);

  return (
    <div
      ref={bind(rootRef)}
      class={cx("lg-glass lg-input", className)}
      style={style}
      data-size={size}
      // Reached by the keyboard it shows a ring, as any control does. Pressed, the caret says enough.
      onPointerdownCapture={() => (pressed.current = true)}
      onFocusin={(event: FocusEvent) => {
        if (event.target === inputRef.current) rootRef.current?.toggleAttribute("data-focus-ring", !pressed.current);
        pressed.current = false;
      }}
      onFocusout={(event: FocusEvent) => {
        if (event.target === inputRef.current) rootRef.current?.removeAttribute("data-focus-ring");
        pressed.current = false;
      }}
      // A press on the icon or the field's edge is a press on the field. Left to itself the press
      // would take the focus straight back off the input.
      onMousedown={(event) => {
        const at = event.target as Element;
        if (at === inputRef.current || at.closest("button")) return;
        event.preventDefault();
        inputRef.current?.focus();
      }}
    >
      {icon == null ? null : <span class="lg-input-icon">{icon}</span>}
      <input
        ref={bind(inputRef)}
        value={value}
        {...props}
        // After the attributes it's given, so a listener among them is called as well rather than in place of this.
        onInput={(event: Event) => {
          props.onInput?.(event);
          setValue((event.currentTarget as HTMLInputElement).value);
          keep();
        }}
      />
      {trailing == null || trailing === false ? null : <span class="lg-input-trailing">{trailing}</span>}
      {(clearable ?? props.type === "search") && value && !props.disabled ? (
        <button
          type="button"
          class="lg-input-clear"
          aria-label="Clear"
          onPointerdown={(event) => event.preventDefault()}
          onClick={() => {
            setValue("");
            inputRef.current?.focus();
          }}
        >
          <svg viewBox="0 0 16 16" fill="currentColor" fill-rule="evenodd" aria-hidden>
            <path d="M8 1a7 7 0 1 0 0 14A7 7 0 0 0 8 1ZM8.00 8.99 9.80 10.79 10.79 9.80 8.99 8.00 10.79 6.20 9.80 5.21 8.00 7.01 6.20 5.21 5.21 6.20 7.01 8.00 5.21 9.80 6.20 10.79Z" />
          </svg>
        </button>
      ) : null}
    </div>
  );
});
