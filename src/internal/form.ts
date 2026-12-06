/** Read the form owner at dispatch time. A field can move or use the form attribute. */
export function afterFormReset(
  document: Document,
  owner: () => HTMLFormElement | null | undefined,
  reset: () => void,
): () => void {
  let timer: ReturnType<typeof setTimeout> | undefined;
  const onReset = (event: Event) => {
    if (event.target !== owner()) return;
    clearTimeout(timer);
    timer = setTimeout(() => {
      if (!event.defaultPrevented) reset();
    });
  };
  document.addEventListener("reset", onReset, true);
  return () => {
    clearTimeout(timer);
    document.removeEventListener("reset", onReset, true);
  };
}

export type Field = HTMLInputElement | HTMLSelectElement;

export function restoreFieldValue(field: Field, value: string | number | boolean): void {
  if (typeof value === "boolean" && "checked" in field) {
    if (field.checked !== value) field.checked = value;
  } else if (field.value !== String(value)) {
    field.value = String(value);
  }
}
