import { act, cleanup, fireEvent, render, screen } from "./utils";
import { afterEach, beforeEach, expect, test, vi } from "vitest";

import { Combobox } from "../src";

beforeEach(() => void vi.useFakeTimers());
// The springs share a frame: one left in flight would hold up the next test's.
afterEach(async () => {
  // Taken down on this clock too: a spring that starts as a control goes would wait on the real one.
  cleanup();
  await act(() => vi.advanceTimersByTimeAsync(2000));
  vi.useRealTimers();
});

const settle = async () => await act(() => vi.advanceTimersByTimeAsync(2000));
const items = [
  { value: "apple", label: "Apple" },
  { value: "apricot", label: "Apricot" },
  { value: "banana", label: "Banana", disabled: true },
  { value: "cherry", label: "Cherry" },
];
const field = () => screen.getByRole("combobox", { name: "Fruit" }) as HTMLInputElement;
const options = () => screen.queryAllByRole("option").map((option) => option.textContent);
const active = () => document.getElementById(field().getAttribute("aria-activedescendant") ?? "")?.textContent ?? null;

test("closed, it has no list; typing opens the list of what matches, the first of it active", async () => {
  await render(<Combobox aria-label="Fruit" items={items} />);
  expect(field().getAttribute("aria-expanded")).toBe("false");
  expect(screen.queryByRole("listbox")).toBeNull();

  await fireEvent.input(field(), { target: { value: "ap" } });
  expect(field().getAttribute("aria-expanded")).toBe("true");
  expect(screen.getByRole("listbox", { name: "Fruit" }).id).toBe(field().getAttribute("aria-controls"));
  expect(options()).toEqual(["Apple", "Apricot"]);
  expect(active()).toBe("Apple");

  await fireEvent.input(field(), { target: { value: "zz" } });
  expect(options()).toEqual([]);
  expect(screen.getByText("No results")).toBeTruthy();
  expect(active()).toBeNull();
});

test("arrows open it and move through what can be chosen, round its ends; Enter chooses, and it closes", async () => {
  const onValueChange = vi.fn();
  await render(<Combobox aria-label="Fruit" items={items} onValueChange={onValueChange} name="fruit" />);
  await fireEvent.keyDown(field(), { key: "ArrowDown" });
  expect(options()).toEqual(["Apple", "Apricot", "Banana", "Cherry"]);
  expect(active()).toBe("Apple");
  await fireEvent.keyDown(field(), { key: "ArrowDown" });
  await fireEvent.keyDown(field(), { key: "ArrowDown" });
  expect(active()).toBe("Cherry");
  await fireEvent.keyDown(field(), { key: "ArrowDown" });
  expect(active()).toBe("Apple");
  await fireEvent.keyDown(field(), { key: "ArrowUp" });
  expect(active()).toBe("Cherry");

  await fireEvent.keyDown(field(), { key: "Enter" });
  expect(onValueChange).toHaveBeenLastCalledWith("cherry");
  expect(field().value).toBe("Cherry");
  expect(field().getAttribute("aria-expanded")).toBe("false");
  expect(document.querySelector<HTMLInputElement>('input[type="hidden"][name="fruit"]')!.value).toBe("cherry");
  expect(field().hasAttribute("name")).toBe(false);
  await settle();
  expect(screen.queryByRole("listbox")).toBeNull();

  // Opened on a choice, it lists everything, the choice active and marked.
  await fireEvent.keyDown(field(), { key: "ArrowUp" });
  expect(options()).toEqual(["Apple", "Apricot", "Banana", "Cherry"]);
  expect(active()).toBe("Cherry");
  expect(screen.getByRole("option", { name: "Cherry" }).getAttribute("aria-selected")).toBe("true");
});

test("a press on an option chooses it without taking focus from the field; one that's disabled can't be chosen", async () => {
  const onValueChange = vi.fn();
  await render(<Combobox aria-label="Fruit" items={items} onValueChange={onValueChange} />);
  await fireEvent.click(field());
  expect(options().length).toBe(4);
  const banana = screen.getByRole("option", { name: "Banana" });
  expect(banana.getAttribute("aria-disabled")).toBe("true");
  expect(await fireEvent.mouseDown(banana)).toBe(false);
  await fireEvent.click(banana);
  expect(onValueChange).not.toHaveBeenCalled();

  await fireEvent.pointerMove(screen.getByRole("option", { name: "Apricot" }));
  expect(active()).toBe("Apricot");
  await fireEvent.click(screen.getByRole("option", { name: "Apricot" }));
  expect(onValueChange).toHaveBeenLastCalledWith("apricot");
  expect(field().value).toBe("Apricot");
});

test("Escape closes the list and keeps to itself; left without a choice the field goes back to the one it had, and emptied it has none", async () => {
  const onValueChange = vi.fn();
  const outer = vi.fn();
  await render(
    <div onKeydown={outer}>
      <Combobox aria-label="Fruit" items={items} defaultValue="apple" onValueChange={onValueChange} />
    </div>,
  );
  expect(field().value).toBe("Apple");
  await fireEvent.input(field(), { target: { value: "ch" } });
  const escape = await fireEvent.keyDown(field(), { key: "Escape" });
  expect(escape).toBe(false);
  expect(outer).not.toHaveBeenCalled();
  expect(field().getAttribute("aria-expanded")).toBe("false");
  expect(field().value).toBe("Apple");
  // Closed, Escape is whatever it's in's.
  await fireEvent.keyDown(field(), { key: "Escape" });
  expect(outer).toHaveBeenCalledTimes(1);

  await fireEvent.input(field(), { target: { value: "ch" } });
  await fireEvent.blur(field());
  expect(field().value).toBe("Apple");
  expect(onValueChange).not.toHaveBeenCalled();

  await fireEvent.input(field(), { target: { value: "" } });
  await fireEvent.blur(field());
  expect(onValueChange).toHaveBeenLastCalledWith(null);
  expect(field().value).toBe("");
});

test("its button opens and closes the list, and isn't a stop for Tab; controlled, the field reads as the value it's given", async () => {
  const { rerender } = await render(<Combobox aria-label="Fruit" items={items} value="apple" />);
  const toggle = screen.getByRole("button", { name: "Show options" });
  expect(toggle.tabIndex).toBe(-1);
  await fireEvent.click(toggle);
  expect(field().getAttribute("aria-expanded")).toBe("true");
  expect(document.activeElement).toBe(field());
  await fireEvent.click(toggle);
  expect(field().getAttribute("aria-expanded")).toBe("false");

  await rerender(<Combobox aria-label="Fruit" items={items} value="cherry" />);
  expect(field().value).toBe("Cherry");
  await rerender(<Combobox aria-label="Fruit" items={items} value={null} />);
  expect(field().value).toBe("");
});

test("given a value before its item, the field reads as the choice once the item arrives", async () => {
  const onInputValueChange = vi.fn();
  const { rerender } = await render(<Combobox aria-label="Fruit" items={[]} value="cherry" onInputValueChange={onInputValueChange} />);
  expect(field().value).toBe("");
  await rerender(<Combobox aria-label="Fruit" items={items} value="cherry" onInputValueChange={onInputValueChange} />);
  expect(field().value).toBe("Cherry");
  expect(onInputValueChange).toHaveBeenLastCalledWith("Cherry");
  // And follows the item's label, should it change.
  await rerender(<Combobox aria-label="Fruit" items={[{ value: "cherry", label: "Kirsche" }]} value="cherry" />);
  expect(field().value).toBe("Kirsche");
});

test("keys pressed while text is being composed are the input method's", async () => {
  const onValueChange = vi.fn();
  await render(<Combobox aria-label="Fruit" items={items} onValueChange={onValueChange} />);
  await fireEvent.input(field(), { target: { value: "ap" } });
  expect(active()).toBe("Apple");
  expect(await fireEvent.keyDown(field(), { key: "ArrowDown", isComposing: true })).toBe(true);
  expect(active()).toBe("Apple");
  expect(await fireEvent.keyDown(field(), { key: "Enter", isComposing: true })).toBe(true);
  expect(await fireEvent.keyDown(field(), { key: "Enter", keyCode: 229 })).toBe(true);
  expect(onValueChange).not.toHaveBeenCalled();
  expect(field().value).toBe("ap");
  await fireEvent.keyDown(field(), { key: "Enter" });
  expect(onValueChange).toHaveBeenLastCalledWith("apple");
});

test("a form's reset puts it back to the value it started with", async () => {
  const onValueChange = vi.fn();
  await render(
    <form>
      <Combobox aria-label="Fruit" name="fruit" items={items} defaultValue="apple" onValueChange={onValueChange} />
      <button type="reset">Reset</button>
    </form>,
  );
  await fireEvent.keyDown(field(), { key: "ArrowDown" });
  await fireEvent.click(screen.getByRole("option", { name: "Cherry" }));
  expect(field().value).toBe("Cherry");
  await fireEvent.click(screen.getByRole("button", { name: "Reset" }));
  await settle();
  expect(field().value).toBe("Apple");
  expect(document.querySelector<HTMLInputElement>('input[name="fruit"]')!.value).toBe("apple");
  expect(onValueChange).toHaveBeenLastCalledWith("apple");
});

test("the active option is lit by a plate that moves to it, as a menu's, and unlit with nothing active", async () => {
  // jsdom has no layout: each option is 32px tall, under the one before.
  const top = vi.spyOn(HTMLElement.prototype, "offsetTop", "get").mockImplementation(function (this: HTMLElement) {
    return this.getAttribute("role") === "option" ? 6 + 32 * [...this.parentElement!.querySelectorAll("[role=option]")].indexOf(this) : 0;
  });
  const tall = vi.spyOn(HTMLElement.prototype, "offsetHeight", "get").mockImplementation(function (this: HTMLElement) {
    return this.getAttribute("role") === "option" ? 32 : 0;
  });
  await render(<Combobox aria-label="Fruit" items={items} />);
  await fireEvent.input(field(), { target: { value: "a" } });
  const plate = screen.getByRole("listbox").querySelector<HTMLElement>(".lg-menu-plate")!;
  expect(plate.getAttribute("aria-hidden")).toBe("true");
  // The first lights up in place, on the first of what's listed.
  expect(active()).toBe("Apple");
  expect([plate.style.opacity, plate.style.transform, plate.style.height]).toEqual(["1", "translateY(6px)", "32px"]);

  await fireEvent.keyDown(field(), { key: "ArrowDown" });
  expect(active()).toBe("Apricot");
  expect(plate.style.transform).toBe("translateY(38px)");

  // Nothing matches: nothing is active, and the plate is gone.
  await fireEvent.input(field(), { target: { value: "zzz" } });
  expect(active()).toBeNull();
  expect(plate.style.opacity).toBe("0");
  top.mockRestore();
  tall.mockRestore();
});

// The field's glass rehearses first; the list's turn comes after it.
async function ahead(): Promise<HTMLElement> {
  for (let i = 0; i < 100 && !document.querySelector(".lg-combobox-card"); i++) {
    await act(() => vi.advanceTimersByTimeAsync(20));
  }
  return document.querySelector<HTMLElement>(".lg-combobox-card")!;
}

test("its list is drawn once ahead of its first opening, out of sight and out of reach", async () => {
  await render(<Combobox aria-label="Fruit" items={items} />);
  expect(document.querySelector(".lg-combobox-card")).toBeNull();

  const card = await ahead();
  expect(card.dataset.phase).toBe("ahead");
  expect(card.getAttribute("aria-hidden")).toBe("true");
  expect(card.inert).toBe(true);
  expect(field().getAttribute("aria-expanded")).toBe("false");
  expect(document.activeElement).toBe(document.body);

  await act(() => vi.runAllTimersAsync());
  expect(document.querySelector(".lg-combobox-card")).toBeNull();
});

test("it opens as usual while its list is being drawn ahead", async () => {
  await render(<Combobox aria-label="Fruit" items={items} />);
  expect((await ahead()).dataset.phase).toBe("ahead");
  await fireEvent.keyDown(field(), { key: "ArrowDown" });

  const card = document.querySelector<HTMLElement>(".lg-combobox-card")!;
  expect(card.dataset.phase).toBe("open");
  expect(card.inert).toBe(false);
  expect(card.hasAttribute("aria-hidden")).toBe(false);
  expect(field().getAttribute("aria-expanded")).toBe("true");
  await settle();
  expect(options()).toHaveLength(items.length);
});

test("it closes all the same when the first frame of its closing finds no time has passed", async () => {
  await render(<Combobox aria-label="Fruit" items={items} />);
  await act(() => vi.runAllTimersAsync());
  await fireEvent.keyDown(field(), { key: "ArrowDown" });
  await settle();

  // A browser may hand a frame the very time the spring was set at, or one before it.
  const now = vi.spyOn(performance, "now").mockReturnValue(performance.now() + 1000);
  await fireEvent.keyDown(field(), { key: "Escape" });
  now.mockRestore();
  await settle();
  expect(document.querySelector(".lg-combobox-card")).toBeNull();
});

test("it comes out of the field as one, its glass faint and it and what it lists at one scale, and ends whole and its own size", async () => {
  await render(<Combobox aria-label="Fruit" items={items} />);
  await act(() => vi.runAllTimersAsync());
  await fireEvent.keyDown(field(), { key: "ArrowDown" });

  const surface = document.querySelector<HTMLElement>(".lg-combobox-card > .lg-menu-surface")!;
  const list = document.querySelector<HTMLElement>(".lg-combobox-list")!;
  expect(surface.style.transform).toBe("scale(0.5)");
  expect(list.style.transform).toBe("scale(0.5)");
  expect(parseFloat(surface.style.opacity)).toBeLessThan(0.5);
  // Its size is its own throughout: only drawn smaller.
  expect(surface.style.width).toBe("");
  expect(surface.style.height).toBe("");

  await settle();
  expect(surface.style.transform).toBe("");
  expect(list.style.transform).toBe("");
  expect(surface.style.opacity).toBe("1");
  expect(list.style.opacity).toBe("1");
});
