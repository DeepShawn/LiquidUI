import { createSSRApp } from "vue";
import { renderToString } from "vue/server-renderer";
import { act, fireEvent, render, screen } from "./utils";
import { expect, test, vi } from "vitest";

import { Checkbox, Glass, Input, Progress, RadioGroup, Select, Slider, Spinner, Stepper } from "../src";

const form = (container: HTMLElement) => Object.fromEntries(new FormData(container.querySelector("form")!));

test("Checkbox ticks, says so, and submits as the browser's own", async () => {
  const onCheckedChange = vi.fn();
  const { container } = await render(
    <form>
      <label>
        <Checkbox name="hidden" onCheckedChange={onCheckedChange} /> Show hidden files
      </label>
    </form>,
  );
  const box = screen.getByRole("checkbox", { name: "Show hidden files" }) as HTMLInputElement;
  expect(box.className).toBe("lg-checkbox");
  expect(form(container)).toEqual({});
  await fireEvent.click(box);
  expect(onCheckedChange).toHaveBeenCalledExactlyOnceWith(true);
  expect(box.checked).toBe(true);
  expect(form(container)).toEqual({ hidden: "on" });
});

test("Checkbox, controlled, waits to be told; and can be neither on nor off", async () => {
  const { rerender } = await render(<Checkbox aria-label="Sync" checked={false} indeterminate />);
  const box = screen.getByRole("checkbox") as HTMLInputElement;
  expect(box.indeterminate).toBe(true);
  await fireEvent.click(box);
  expect(box.checked).toBe(false);
  await rerender(<Checkbox aria-label="Sync" checked />);
  expect(box.checked).toBe(true);
  expect(box.indeterminate).toBe(false);
});

const looks = [
  { value: "light", label: "Light" },
  { value: "dark", label: "Dark" },
  { value: "auto", label: "Automatic", disabled: true },
];

test("RadioGroup holds one choice, says when it changes, and submits it", async () => {
  const onValueChange = vi.fn();
  const { container } = await render(
    <form>
      <RadioGroup aria-label="Appearance" name="look" items={looks} defaultValue="light" onValueChange={onValueChange} />
    </form>,
  );
  expect(screen.getByRole("radiogroup", { name: "Appearance" })).toBeTruthy();
  expect((screen.getByRole("radio", { name: "Light" }) as HTMLInputElement).checked).toBe(true);
  expect((screen.getByRole("radio", { name: "Automatic" }) as HTMLInputElement).disabled).toBe(true);
  await fireEvent.click(screen.getByRole("radio", { name: "Dark" }));
  expect(onValueChange).toHaveBeenCalledExactlyOnceWith("dark");
  expect(form(container)).toEqual({ look: "dark" });
});

test("two RadioGroups without names don't share a choice", async () => {
  await render(
    <>
      <RadioGroup aria-label="One" items={looks} defaultValue="light" />
      <RadioGroup aria-label="Two" items={looks} defaultValue="dark" />
    </>,
  );
  expect(screen.getAllByRole("radio", { checked: true })).toHaveLength(2);
});

test("Stepper steps between its bounds, in whole steps, and submits its number", async () => {
  const onValueChange = vi.fn();
  const { container } = await render(
    <form>
      <Stepper aria-label="Zoom" name="zoom" defaultValue={0.1} min={0} max={0.3} step={0.1} onValueChange={onValueChange} />
    </form>,
  );
  const up = screen.getByRole("button", { name: "Increase" }) as HTMLButtonElement;
  const down = screen.getByRole("button", { name: "Decrease" }) as HTMLButtonElement;
  // From the keyboard, a click with no press before it.
  await fireEvent.click(up);
  await fireEvent.click(up);
  await fireEvent.click(up);
  expect(onValueChange.mock.calls).toEqual([[0.2], [0.3]]);
  // At its most it's marked off, and keeps the focus it may have.
  expect(up.getAttribute("aria-disabled")).toBe("true");
  expect(up.disabled).toBe(false);
  expect(form(container)).toEqual({ zoom: "0.3" });
  expect(screen.getByRole("status").textContent).toBe("0.3");
  await fireEvent.click(down);
  await fireEvent.click(down);
  await fireEvent.click(down);
  expect(down.getAttribute("aria-disabled")).toBe("true");
  expect(form(container)).toEqual({ zoom: "0" });
  expect(screen.getByRole("group", { name: "Zoom" }).className).toBe("lg-glass lg-stepper");
});

test("Select shows its first choice, says when another is chosen, and submits it", async () => {
  const onValueChange = vi.fn();
  const { container } = await render(
    <form>
      <Select aria-label="Appearance" name="look" items={looks} onValueChange={onValueChange} />
    </form>,
  );
  const select = screen.getByRole("combobox", { name: "Appearance" }) as HTMLSelectElement;
  expect(select.value).toBe("light");
  expect(select.parentElement!.className).toBe("lg-glass lg-select");
  await fireEvent.change(select, { target: { value: "dark" } });
  expect(onValueChange).toHaveBeenCalledExactlyOnceWith("dark");
  expect(form(container)).toEqual({ look: "dark" });
  expect((screen.getByRole("option", { name: "Automatic" }) as HTMLOptionElement).disabled).toBe(true);
});

test("Progress says how far along it is, or that it isn't known", async () => {
  const { rerender } = await render(<Progress aria-label="Uploading" value={30} max={120} />);
  const bar = screen.getByRole("progressbar", { name: "Uploading" });
  expect(bar.getAttribute("aria-valuenow")).toBe("30");
  expect(bar.getAttribute("aria-valuemax")).toBe("120");
  expect(bar.style.getPropertyValue("--lg-progress")).toBe("0.25");
  await rerender(<Progress aria-label="Uploading" value={200} max={120} />);
  expect(bar.getAttribute("aria-valuenow")).toBe("120");
  expect(bar.style.getPropertyValue("--lg-progress")).toBe("1");
  await rerender(<Progress aria-label="Uploading" />);
  expect(bar.hasAttribute("aria-valuenow")).toBe(false);
  expect(bar.hasAttribute("data-indeterminate")).toBe(true);
});

test("a form's reset puts Select and Stepper back to what they started as, and they say so", async () => {
  const onLook = vi.fn();
  const onZoom = vi.fn();
  const { container } = await render(
    <form>
      <Select aria-label="Appearance" name="look" items={looks} defaultValue="dark" onValueChange={onLook} />
      <Stepper aria-label="Zoom" name="zoom" defaultValue={2} onValueChange={onZoom} />
    </form>,
  );
  const select = screen.getByRole("combobox") as HTMLSelectElement;
  await fireEvent.change(select, { target: { value: "light" } });
  await fireEvent.click(screen.getByRole("button", { name: "Increase" }));
  expect(form(container)).toEqual({ look: "light", zoom: "3" });

  await act(async () => {
    container.querySelector("form")!.reset();
    await new Promise((done) => setTimeout(done));
  });
  expect(form(container)).toEqual({ look: "dark", zoom: "2" });
  expect(select.value).toBe("dark");
  expect(onLook).toHaveBeenLastCalledWith("dark");
  expect(onZoom).toHaveBeenLastCalledWith(2);
});

test("native form reset restores text, checkbox and range state", async () => {
  const { container } = await render(
    <form>
      <Input name="text" aria-label="Text" defaultValue="Initial" clearable />
      <Checkbox name="check" aria-label="Check" defaultChecked />
      <Slider name="volume" aria-label="Volume" defaultValue={30} />
    </form>,
  );
  await fireEvent.input(screen.getByRole("textbox"), { target: { value: "Edited" } });
  await fireEvent.click(screen.getByRole("checkbox"));
  await fireEvent.input(screen.getByRole("slider"), { target: { value: "80" } });
  expect(form(container)).toEqual({ text: "Edited", volume: "80" });
  await act(async () => {
    container.querySelector("form")!.reset();
    await new Promise((done) => setTimeout(done));
  });
  expect(form(container)).toEqual({ text: "Initial", check: "on", volume: "30" });
  expect(screen.getByRole("slider").parentElement!.style.getPropertyValue("--lg-progress")).toBe("0.3");
});

test("numeric styles keep unitless values and add pixels to lengths", async () => {
  await render(<Glass style={{ opacity: 0.5, zIndex: 2, lineHeight: 1.5, width: 126 }}>Glass</Glass>);
  const style = screen.getByText("Glass").style;
  expect([style.opacity, style.zIndex, style.lineHeight, style.width]).toEqual(["0.5", "2", "1.5", "126px"]);
});

test("Stepper steps on a press, and keeps stepping while it's held", async () => {
  vi.useFakeTimers();
  const onValueChange = vi.fn();
  await render(<Stepper aria-label="Copies" defaultValue={1} max={5} onValueChange={onValueChange} />);
  const up = screen.getByRole("button", { name: "Increase" });
  await fireEvent.pointerDown(up, { button: 0 });
  expect(onValueChange).toHaveBeenLastCalledWith(2);
  // The click that ends a press doesn't step again.
  await fireEvent.pointerUp(up);
  await fireEvent.click(up, { detail: 1 });
  expect(onValueChange).toHaveBeenCalledOnce();

  await fireEvent.pointerDown(up, { button: 0 });
  for (let i = 0; i < 14; i++) await act(() => vi.advanceTimersByTimeAsync(50));
  await fireEvent.pointerUp(up);
  expect(onValueChange).toHaveBeenLastCalledWith(5);
  await act(() => vi.advanceTimersByTimeAsync(500));
  expect(onValueChange).toHaveBeenCalledTimes(4);
  vi.useRealTimers();
});

test("Spinner is a progress bar of unknown length, named Loading unless told otherwise", async () => {
  const { rerender } = await render(<Spinner />);
  const spinner = screen.getByRole("progressbar", { name: "Loading" });
  expect(spinner.hasAttribute("aria-valuenow")).toBe(false);
  expect(spinner.children).toHaveLength(8);
  expect(spinner.hasAttribute("data-size")).toBe(false);
  await rerender(<Spinner size="lg" aria-label="Loading messages" />);
  expect(screen.getByRole("progressbar", { name: "Loading messages" }).dataset.size).toBe("lg");
});

test("radio names are distinct in one app and stable across server renders", async () => {
  const items = [{ value: "day", label: "Day" }];
  const app = () => createSSRApp({
    render: () => <section><RadioGroup items={items} /><RadioGroup items={items} /></section>,
  });
  const first = await renderToString(app());
  const names = [...first.matchAll(/name="([^"]+)"/g)].map((match) => match[1]);
  expect(names).toHaveLength(2);
  expect(names[0]).not.toBe(names[1]);
  expect(await renderToString(app())).toBe(first);
});
