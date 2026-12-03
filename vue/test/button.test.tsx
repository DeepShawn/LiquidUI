import { act, bind, createRef, fireEvent, render, screen } from "./utils";
import type { CSSProperties } from "../src/internal/hooks";
import { defineComponent, h, ref } from "vue";
import { expect, test, vi } from "vitest";

import { Button } from "../src";

test("renders a labelled button", async () => {
  await render(<Button>Continue</Button>);
  const button = screen.getByRole("button", { name: "Continue" });
  expect(button.getAttribute("type")).toBe("button");
  expect(button.hasAttribute("data-icon")).toBe(false);
});

test("is round with only an icon", async () => {
  await render(<Button icon={<svg />} aria-label="Share" />);
  expect(screen.getByRole("button", { name: "Share" }).dataset.icon).toBe("only");
});

test("forwards its ref and props", async () => {
  const ref = createRef<HTMLButtonElement>();
  await render(<Button ref={bind(ref)} class="extra" disabled>Save</Button>);
  expect(ref.current).toBe(screen.getByRole("button"));
  expect(ref.current?.className).toBe("lg-glass lg-button extra");
  expect(ref.current?.disabled).toBe(true);
});

test("marks its variant and destructive role", async () => {
  await render(
    <>
      <Button>Glass</Button>
      <Button variant="filled" destructive>Delete</Button>
    </>,
  );
  const glass = screen.getByRole("button", { name: "Glass" });
  const remove = screen.getByRole("button", { name: "Delete" });
  expect(glass.hasAttribute("data-variant")).toBe(false);
  expect(glass.hasAttribute("data-destructive")).toBe(false);
  expect(remove.dataset.variant).toBe("filled");
  expect(remove.dataset.destructive).toBe("");
});

test("takes a custom tint", async () => {
  await render(<Button variant="filled" tint="#ff8d28">Order</Button>);
  const button = screen.getByRole("button", { name: "Order" });
  expect(button.hasAttribute("data-tint")).toBe(true);
  expect(button.style.getPropertyValue("--lg-tint")).toBe("#ff8d28");
});

test("Enter and Space press it as a pointer does, for long enough to be seen", async () => {
  vi.useFakeTimers();
  await render(<Button>Save</Button>);
  const button = screen.getByRole("button", { name: "Save" });
  await fireEvent.keyDown(button, { key: "a" });
  expect(button.hasAttribute("data-pressed")).toBe(false);
  await fireEvent.keyDown(button, { key: "Enter" });
  expect(button.hasAttribute("data-pressed")).toBe(true);
  // Enter is up within a few frames; the press outlasts it.
  await fireEvent.keyUp(button, { key: "Enter" });
  expect(button.hasAttribute("data-pressed")).toBe(true);
  await act(() => vi.advanceTimersByTimeAsync(150));
  expect(button.hasAttribute("data-pressed")).toBe(false);
  // Held, it stays pressed until the key is up, whatever other key comes up meanwhile.
  await fireEvent.keyDown(button, { key: " " });
  await act(() => vi.advanceTimersByTimeAsync(500));
  await fireEvent.keyUp(button, { key: "Shift" });
  expect(button.hasAttribute("data-pressed")).toBe(true);
  await fireEvent.keyUp(button, { key: " " });
  await act(() => vi.advanceTimersByTimeAsync(0));
  expect(button.hasAttribute("data-pressed")).toBe(false);
  vi.useRealTimers();
});

test("a key presses nothing that's disabled, and a shortcut isn't a press", async () => {
  await render(
    <>
      <Button>Save</Button>
      <Button aria-disabled="true">Send</Button>
    </>,
  );
  const save = screen.getByRole("button", { name: "Save" });
  await fireEvent.keyDown(save, { key: "Enter", metaKey: true });
  expect(save.hasAttribute("data-pressed")).toBe(false);
  const send = screen.getByRole("button", { name: "Send" });
  await fireEvent.keyDown(send, { key: "Enter" });
  expect(send.hasAttribute("data-pressed")).toBe(false);
});

test("rehearses its press on a copy that's out of reach, and one that's disabled once it's enabled", async () => {
  vi.useFakeTimers();
  const form = (off: boolean) => (
    <form>
      <Button id="save" name="save" type="submit">
        Save
      </Button>
      <Button disabled={off} class="off">
        Off
      </Button>
    </form>
  );
  const { rerender } = await render(form(true));
  const copies = () => [...document.querySelectorAll<HTMLElement>(".lg-button .lg-button")];
  for (let i = 0; i < 100 && !copies().length; i++) await act(() => vi.advanceTimersByTimeAsync(20));

  expect(copies()).toHaveLength(1);
  const copy = copies()[0]!;
  expect(copy.parentElement).toBe(screen.getByRole("button", { name: "Save" }));
  expect(copy.dataset.pressed).toBe("");
  expect(copy.inert).toBe(true);
  expect(copy.getAttribute("aria-hidden")).toBe("true");
  expect(copy.id).toBe("");
  expect(copy.hasAttribute("name")).toBe(false);
  expect(screen.getByRole("button", { name: "Save" }).dataset.pressed).toBeUndefined();

  await act(() => vi.runAllTimersAsync());
  expect(copies()).toHaveLength(0);

  await rerender(form(false));
  for (let i = 0; i < 100 && !copies().length; i++) await act(() => vi.advanceTimersByTimeAsync(20));
  expect(copies().map((copy) => copy.parentElement)).toEqual([screen.getByRole("button", { name: "Off" })]);
  await act(() => vi.runAllTimersAsync());
  expect(copies()).toHaveLength(0);
  vi.useRealTimers();
});

test("rehearses nothing where it isn't laid out", async () => {
  vi.useFakeTimers();
  const rects = vi.spyOn(Element.prototype, "getClientRects").mockReturnValue([] as unknown as DOMRectList);
  await render(<Button>Save</Button>);
  for (let i = 0; i < 40; i++) {
    await act(() => vi.advanceTimersByTimeAsync(20));
    expect(document.querySelectorAll(".lg-button .lg-button")).toHaveLength(0);
  }
  expect(screen.getByRole("button").textContent).toBe("Save");
  rects.mockRestore();
  vi.useRealTimers();
});

test("rehearses only once the page has been left alone, not in the middle of a press or a key", async () => {
  vi.useFakeTimers();
  await fireEvent.keyDown(window, { key: "a" });
  await render(<Button>Save</Button>);
  const copies = () => document.querySelectorAll(".lg-button .lg-button").length;
  await act(() => vi.advanceTimersByTimeAsync(300));
  expect(copies()).toBe(0);
  // Pressed again meanwhile, it waits again.
  await fireEvent.pointerDown(window);
  await fireEvent.pointerUp(window);
  await act(() => vi.advanceTimersByTimeAsync(500));
  expect(copies()).toBe(0);
  await act(() => vi.advanceTimersByTimeAsync(200));
  expect(copies()).toBe(1);
  await act(() => vi.runAllTimersAsync());
  expect(copies()).toBe(0);
  vi.useRealTimers();
});

test("rehearses nothing while a press is held, however long, and calls off one under way as a press begins", async () => {
  vi.useFakeTimers();
  await fireEvent.pointerDown(window);
  await render(<Button>Save</Button>);
  const copies = () => document.querySelectorAll(".lg-button .lg-button").length;
  // A drag that goes on past any patience: nothing is drawn ahead in the middle of it.
  await act(() => vi.advanceTimersByTimeAsync(9000));
  expect(copies()).toBe(0);
  await fireEvent.pointerUp(window);
  await act(() => vi.advanceTimersByTimeAsync(700));
  expect(copies()).toBe(1);
  // A press that begins while it's under way calls it off; it's drawn once the page is left alone again.
  await fireEvent.pointerDown(window);
  expect(copies()).toBe(0);
  await fireEvent.pointerUp(window);
  await act(() => vi.advanceTimersByTimeAsync(700));
  expect(copies()).toBe(1);
  await act(() => vi.runAllTimersAsync());
  expect(copies()).toBe(0);
  vi.useRealTimers();
});

test("one that wasn't laid out as the page went idle rehearses once it is", async () => {
  vi.useFakeTimers();
  const watching: (() => void)[] = [];
  const laid = () => watching.forEach((each) => each());
  const Observer = globalThis.ResizeObserver;
  globalThis.ResizeObserver = class {
    constructor(callback: ResizeObserverCallback) {
      watching.push(() => callback([], this as unknown as ResizeObserver));
    }
    observe() {}
    unobserve() {}
    disconnect() {}
  };
  const rects = vi.spyOn(Element.prototype, "getClientRects").mockReturnValue([] as unknown as DOMRectList);
  await render(<Button>Save</Button>);
  const copies = () => document.querySelectorAll(".lg-button .lg-button").length;
  await act(() => vi.advanceTimersByTimeAsync(1500));
  expect(copies()).toBe(0);

  // The panel it's in is shown.
  rects.mockRestore();
  laid();
  let made = 0;
  for (let i = 0; i < 60 && !made; i++) {
    await act(() => vi.advanceTimersByTimeAsync(20));
    made = copies();
  }
  expect(made).toBe(1);
  await act(() => vi.runAllTimersAsync());
  globalThis.ResizeObserver = Observer;
  vi.useRealTimers();
});

test("its rehearsal's copy carries no hook a test finds the button by", async () => {
  vi.useFakeTimers();
  const rects = vi.spyOn(Element.prototype, "getClientRects").mockReturnValue([{}] as unknown as DOMRectList);
  await render(
    <Button data-testid="save" data-cy="save">
      <span data-testid="label">Save</span>
    </Button>,
  );
  let copy: Element | null = null;
  for (let i = 0; i < 100 && !copy; i++) {
    await act(() => vi.advanceTimersByTimeAsync(20));
    copy = document.querySelector(".lg-button .lg-button");
  }
  expect(copy).toBeTruthy();
  expect(document.querySelectorAll("[data-testid=save]")).toHaveLength(1);
  expect(document.querySelectorAll("[data-testid=label]")).toHaveLength(1);
  expect(document.querySelectorAll("[data-cy]")).toHaveLength(1);
  await act(() => vi.runAllTimersAsync());
  rects.mockRestore();
  vi.useRealTimers();
});

test("one its fieldset had disabled rehearses once the fieldset no longer does", async () => {
  vi.useFakeTimers();
  const rects = vi.spyOn(Element.prototype, "getClientRects").mockReturnValue([{}] as unknown as DOMRectList);
  const { container } = await render(
    <fieldset disabled>
      <Button>Save</Button>
    </fieldset>,
  );
  const copies = () => document.querySelectorAll(".lg-button .lg-button").length;
  await act(() => vi.advanceTimersByTimeAsync(1500));
  expect(copies()).toBe(0);

  container.querySelector("fieldset")!.disabled = false;
  let made = 0;
  for (let i = 0; i < 100 && !made; i++) {
    await act(() => vi.advanceTimersByTimeAsync(20));
    made = copies();
  }
  expect(made).toBe(1);
  await act(() => vi.runAllTimersAsync());
  rects.mockRestore();
  vi.useRealTimers();
});

test("loading shows a spinner, keeps focus and takes no presses", async () => {
  const onClick = vi.fn();
  const { rerender } = await render(<Button onClick={onClick}>Save</Button>);
  const button = screen.getByRole("button", { name: "Save" });
  await fireEvent.click(button);
  expect(onClick).toHaveBeenCalledTimes(1);

  await rerender(
    <Button loading onClick={onClick}>
      Save
    </Button>,
  );
  expect(button.getAttribute("aria-busy")).toBe("true");
  expect(button.getAttribute("aria-disabled")).toBe("true");
  expect(button.hasAttribute("disabled")).toBe(false);
  expect(button.dataset.icon).toBe("");
  expect(button.querySelector(".lg-spinner")).not.toBeNull();
  await fireEvent.click(button);
  expect(onClick).toHaveBeenCalledTimes(1);
  // The spinner isn't part of its name.
  expect(screen.getByRole("button", { name: "Save" })).toBe(button);

  // Done: it takes presses again at once, while the spinner slides out.
  await rerender(<Button onClick={onClick}>Save</Button>);
  expect(button.hasAttribute("aria-busy")).toBe(false);
  expect(button.hasAttribute("aria-disabled")).toBe(false);
  await fireEvent.click(button);
  expect(onClick).toHaveBeenCalledTimes(2);
});

test("a new label and loading spinner spring from the button's previous width", async () => {
  const busy = ref(false);
  const App = defineComponent(() => () =>
    h(Button, { loading: busy.value }, () => busy.value ? "Preparing document" : "Print"),
  );
  const width = vi.spyOn(HTMLElement.prototype, "offsetWidth", "get").mockImplementation(function (this: HTMLElement) {
    return this.textContent?.includes("Preparing document") ? 180 : 60;
  });
  try {
    await render(<App />);
    const button = screen.getByRole("button", { name: "Print" });
    await act(() => { busy.value = true; });
    expect(button.hasAttribute("data-morphing")).toBe(true);
    expect(button.style.width).toBe("60px");
  } finally {
    width.mockRestore();
  }
});

test("a drag stretches it under a press, and --lg-press-stretch: none keeps it its shape, set on it or above it", async () => {
  // Springs settle at once for someone who's asked for less motion: what a press heads for is what's seen.
  const media = vi.spyOn(window, "matchMedia").mockImplementation(
    (query) => ({ matches: query.includes("prefers-reduced-motion"), media: query, addEventListener() {}, removeEventListener() {} }) as never,
  );
  const rect = vi.spyOn(HTMLElement.prototype, "getBoundingClientRect").mockReturnValue(new DOMRect(0, 0, 100, 40));
  const none = { "--lg-press-stretch": "none" } as CSSProperties;
  await render(
    <>
      <Button>Usual</Button>
      <Button style={{ "--lg-press-stretch": "normal" } as CSSProperties}>Normal</Button>
      <Button style={none}>Still</Button>
      <div style={none}>
        <Button>Still too</Button>
      </div>
    </>,
  );
  // Pressed in its middle and dragged 100px to the right: how far it's scaled each way, and how far it's pulled.
  const dragged = async (name: string) => {
    const button = screen.getByRole("button", { name });
    await fireEvent.pointerDown(button, { pointerId: 1, isPrimary: true, button: 0, pointerType: "mouse", clientX: 50, clientY: 20 });
    const pressed = Number(button.style.scale.split(" ")[0]);
    await fireEvent.pointerMove(window, { pointerId: 1, clientX: 150, clientY: 20 });
    const [across, down] = button.style.scale.split(" ").map(Number);
    const pulled = parseFloat(button.style.translate);
    await fireEvent.pointerUp(window, { pointerId: 1 });
    expect(button.style.scale).toBe("1 1");
    return { pressed, across: across!, down: down!, pulled };
  };

  // A mouse's press grows its longer side 6px. The drag stretches it along its way and squashes it across.
  const usual = await dragged("Usual");
  expect(usual.pressed).toBeCloseTo(1.06);
  expect(usual.across).toBeGreaterThan(1.06);
  expect(usual.down).toBeLessThan(1.06);
  expect(usual.across * usual.down).toBeCloseTo(1.06 ** 2);
  expect(usual.pulled).toBeGreaterThan(0);
  expect(await dragged("Normal")).toEqual(usual);

  // Told to keep its shape, it still grows under the press.
  const still = { pressed: 1.06, across: 1.06, down: 1.06, pulled: 0 };
  expect(await dragged("Still")).toEqual(still);
  expect(await dragged("Still too")).toEqual(still);
  media.mockRestore();
  rect.mockRestore();
});
