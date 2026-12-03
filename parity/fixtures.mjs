// One tree supplies both framework adapters, including the same labels, defaults and layout.
export function fixture(control) {
  const ranges = ["Day", "Week", "Month"].map(label => ({ value: label, label }));
  const draw = (name, props, label) => control(name, props, label);
  return [
    draw("Glass", { interactive: true, variant: "regular", style: { padding: "10px 18px", borderRadius: "20px" } }, "Glass"),
    draw("Button", { variant: "filled" }, "Continue"),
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
