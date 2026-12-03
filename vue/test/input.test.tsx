import { bind, createRef, fireEvent, render, screen } from "./utils";
import { expect, test, vi } from "vitest";

import { Input } from "../src";

test("types uncontrolled and reports each change", async () => {
  const onValueChange = vi.fn();
  await render(<Input aria-label="Name" placeholder="Name" onValueChange={onValueChange} />);
  const input = screen.getByRole("textbox", { name: "Name" }) as HTMLInputElement;
  await fireEvent.input(input, { target: { value: "Ada" } });
  expect(input.value).toBe("Ada");
  expect(onValueChange).toHaveBeenCalledWith("Ada");
});

test("follows a controlled value and forwards input props", async () => {
  const ref = createRef<HTMLInputElement>();
  await render(<Input ref={bind(ref)} aria-label="Email" type="email" value="a@b.co" onValueChange={() => {}} icon={<svg />} />);
  expect(ref.current?.value).toBe("a@b.co");
  expect(ref.current?.type).toBe("email");
  expect(ref.current?.parentElement?.querySelector(".lg-input-icon")).toBeTruthy();
});

test("a press on the icon or the field's edge puts the caret in the input, and keeps it there", async () => {
  await render(<Input aria-label="Name" icon={<svg data-testid="glyph" />} />);
  const input = screen.getByRole("textbox", { name: "Name" });
  // Not cancelled, a press outside the input would take the focus off it again.
  expect(await fireEvent.mouseDown(screen.getByTestId("glyph"))).toBe(false);
  expect(document.activeElement).toBe(input);
  input.blur();
  expect(await fireEvent.mouseDown(input.parentElement!)).toBe(false);
  expect(document.activeElement).toBe(input);
  // A press on the input itself is the browser's: it places the caret and selects.
  expect(await fireEvent.mouseDown(input)).toBe(true);
});

test("shows a ring when the keyboard brings the focus, and none when a press does", async () => {
  await render(<Input aria-label="Name" />);
  const input = screen.getByRole("textbox", { name: "Name" });
  const field = input.parentElement!;
  input.focus();
  expect(field.hasAttribute("data-focus-ring")).toBe(true);
  input.blur();
  expect(field.hasAttribute("data-focus-ring")).toBe(false);
  await fireEvent.pointerDown(input);
  input.focus();
  expect(field.hasAttribute("data-focus-ring")).toBe(false);
  // Left and come back to by Tab, it shows again.
  input.blur();
  input.focus();
  expect(field.hasAttribute("data-focus-ring")).toBe(true);
});

test("holds what it's given after the text, and clears with a button when it's clearable", async () => {
  const { rerender } = await render(<Input aria-label="Width" defaultValue="240" trailing="px" />);
  const input = screen.getByRole("textbox", { name: "Width" }) as HTMLInputElement;
  const field = input.parentElement!;
  expect(field.querySelector(".lg-input-trailing")!.textContent).toBe("px");
  expect(input.nextElementSibling!.className).toBe("lg-input-trailing");
  // Only a search field clears unless it's asked to.
  expect(field.querySelector(".lg-input-clear")).toBeNull();
  await rerender(<Input aria-label="Width" defaultValue="240" trailing={null} clearable />);
  expect(field.querySelector(".lg-input-trailing")).toBeNull();
  await fireEvent.click(field.querySelector(".lg-input-clear")!);
  expect(input.value).toBe("");
  expect(field.querySelector(".lg-input-clear")).toBeNull();
  await rerender(<Input aria-label="Width" type="search" value="a" clearable={false} />);
  expect(field.querySelector(".lg-input-clear")).toBeNull();
});
