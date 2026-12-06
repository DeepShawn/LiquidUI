import { useEffect, useRef, type RefObject } from "react";
import { afterFormReset, restoreFieldValue, type Field } from "./form";

export function useFormReset<T extends string | number | boolean>(
  field: RefObject<Field | null>,
  value: T,
  initial: T,
  setValue?: (next: T) => void,
): void {
  const latest = useRef({ value, initial, setValue });
  latest.current = { value, initial, setValue };
  useEffect(() => {
    const element = field.current;
    if (!element) return;
    return afterFormReset(element.ownerDocument, () => element.form, () => {
      const { value, initial, setValue } = latest.current;
      // Keep the field in step with React until the reset value is committed.
      restoreFieldValue(element, value);
      if (setValue && !Object.is(value, initial)) setValue(initial);
    });
  }, [field]);
}
