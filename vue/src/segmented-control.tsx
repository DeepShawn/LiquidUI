import { forwardRef, type HTMLAttributes, type ReactNode, bind } from "./internal/hooks";

import { Segments } from "./internal/segments";

export interface SegmentedControlItem {
  value: string;
  label: ReactNode;
}

export interface SegmentedControlProps extends Omit<HTMLAttributes<HTMLDivElement>, "defaultValue" | "onChange"> {
  items: SegmentedControlItem[];
  /** The selected segment's `value`, or `null` for none. */
  value?: string | null;
  defaultValue?: string | null;
  onValueChange?: (value: string) => void;
  /** Its height: `sm` 28, `md` 32 or `lg` 40 px. With none, its own, or the `size` of the Modal it's in. */
  size?: "sm" | "md" | "lg";
}

/**
 * A choice between a few options, as iOS 26's segmented control: a thumb on a
 * track that, held or dragged, lifts into a lens over the labels.
 */
export const SegmentedControl = /* @__PURE__ */ forwardRef<SegmentedControlProps, HTMLDivElement>("LgSegmentedControl", { props: ["items", "defaultValue", "size"], models: {value: "onValueChange"} }, function SegmentedControl({ size, ...props }, ref) {
  return <Segments ref={bind(ref)} kind="segmented" data-size={size} {...props} />;
});
