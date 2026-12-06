// One tree supplies both framework adapters, including the same labels, defaults and layout.
export function fixture(control, loading = false) {
  const ranges = ["Day", "Week", "Month"].map(label => ({ value: label, label }));
  const draw = (name, props, label) => control(name, props, label);
  return [
    draw("Glass", { interactive: true, variant: "regular", style: { padding: "10px 18px", borderRadius: "20px" } }, "Glass"),
    draw("Button", { variant: "filled", loading }, "Continue"),
    draw("Button", { destructive: true }, "Delete"),
    draw("Switch", { "aria-label": "Wi-Fi" }),
    draw("Checkbox", { "aria-label": "Download", defaultChecked: true }),
    draw("Stepper", { "aria-label": "Copies", defaultValue: 3, min: 1, max: 9 }),
    draw("Input", { "aria-label": "Name", defaultValue: "LiquidUI" }),
    draw("SearchField", { "aria-label": "Search", placeholder: "Search" }),
    draw("Combobox", { "aria-label": "Period", items: ranges, defaultValue: "Day" }),
    draw("Slider", { "aria-label": "Volume", style: { width: "164px" }, defaultValue: 40 }),
    draw("Progress", { "aria-label": "Loading", style: { width: "140px" }, value: 0.6 }),
    draw("Spinner", { size: "sm" }),
    draw("RadioGroup", { "aria-label": "View", items: ranges, defaultValue: "Day", orientation: "horizontal" }),
    draw("Select", { "aria-label": "Start", items: ranges, defaultValue: "Day" }),
    draw("Menu", { "aria-label": "More", items: [{ label: "Rename" }, "separator", { label: "Delete", destructive: true }] }),
    draw("SegmentedControl", { "aria-label": "Range", items: ranges, defaultValue: "Day" }),
    draw("TabBar", { "aria-label": "Sections", items: ranges, defaultValue: "Day" }),
  ];
}

export function overlayFixture(control, overlay) {
  if (!overlay) return null;
  const { kind, open } = overlay;
  return control(kind, { open, title: "Details", "aria-label": "Motion " + kind }, "Sample content");
}

export function interactionFixture(draw) {
  const choices = [{ value: "one", label: "One" }, { value: "two", label: "Two" }];
  return draw("main", { id: "interactions" }, [
    draw("form", { id: "fields" }, [
      draw("Input", { name: "text", "aria-label": "Text", defaultValue: "Original" }),
      draw("SearchField", { name: "search", "aria-label": "Search", defaultValue: "Query" }),
      draw("Checkbox", { name: "check", "aria-label": "Check", defaultChecked: true }),
      draw("Slider", { name: "volume", "aria-label": "Volume", defaultValue: 30 }),
      draw("Select", { name: "select", "aria-label": "Select", items: choices, defaultValue: "two" }),
      draw("RadioGroup", { name: "radio", "aria-label": "Radio group", items: choices, defaultValue: "one" }),
      draw("Stepper", { name: "step", "aria-label": "Step", defaultValue: 2 }),
      draw("Combobox", { name: "combo", "aria-label": "Combobox", items: choices, defaultValue: "one" }),
      draw("button", { type: "reset" }, ["Reset"]),
    ]),
    draw("form", { id: "controlled-fields" }, [
      draw("Input", { name: "text", "aria-label": "Controlled text", value: "Owner's value" }),
      draw("Checkbox", { name: "check", "aria-label": "Controlled check", checked: true }),
      draw("Slider", { name: "volume", "aria-label": "Controlled volume", value: 60 }),
      draw("Select", { name: "select", "aria-label": "Controlled select", items: choices, value: "two", defaultValue: "one" }),
      draw("RadioGroup", { name: "radio", "aria-label": "Controlled choices", items: choices, value: "two" }),
      draw("button", { type: "reset" }, ["Reset controlled fields"]),
    ]),
    draw("Switch", { "aria-label": "Toggle" }),
    draw("ContextMenu", { "aria-label": "Item actions", items: [{ label: "Open" }, { label: "Remove" }] }, [
      draw("button", { type: "button" }, ["Item"]),
    ]),
  ]);
}
