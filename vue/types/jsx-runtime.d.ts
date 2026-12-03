// Types for Vue's JSX runtime as these controls use it. Vue's own JSX types
// check each element's attributes strictly; the controls were written for
// React's, which differ in small ways (children, data and aria attributes,
// event casing), so here elements take any attributes and components any
// props. Vue still checks props at runtime. tsconfig.json maps
// vue/jsx-runtime here for type checking only: the code runs on Vue's own.
import type { VNode } from "vue";

export { Fragment } from "vue";
export declare function jsx(type: unknown, props: unknown, key?: unknown): VNode;
export declare const jsxs: typeof jsx;
export declare const jsxDEV: typeof jsx;

export namespace JSX {
  type Element = VNode;
  interface ElementClass {
    $props: Record<string, any>;
  }
  interface ElementAttributesProperty {
    $props: Record<string, any>;
  }
  interface ElementChildrenAttribute {
    children: {};
  }
  interface IntrinsicAttributes {
    key?: string | number | symbol;
    ref?: unknown;
    [name: string]: any;
  }
  interface Attributes {
    [listener: `on${string}`]: ((event: any) => void) | undefined;
    [name: string]: any;
  }
  interface IntrinsicElements {
    [tag: string]: Attributes;
  }
}
