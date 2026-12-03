/**
 * Hooks on Vue.
 *
 * LiquidUI was written with React's hooks, and its optics lean on their
 * exact timing: state read and set while rendering, effects that compare
 * what they saw last time, refs that outlive renders. Rather than recast
 * every control, each one is a Vue component whose render function calls
 * these, and they keep React's contract on Vue's own reactivity:
 *
 * - `useState` is a shallow ref read while rendering, so setting it renders
 *   again. Set while rendering, the render runs again at once, as React's does.
 * - `useLayout` and `useEffect` run after Vue has patched the DOM, before the
 *   page is painted, when their dependencies changed (or after every render
 *   with none), each cleaning up after its last run first.
 * - `useRef` is a plain `{ current }` that lasts as long as the component.
 *
 * Only `component()` sets up the bookkeeping; call these from its render.
 */
import {
  nextTick,
  useId as vueUseId,
  cloneVNode,
  Comment,
  defineComponent,
  isVNode,
  Text,
  h,
  inject,
  onBeforeUnmount,
  onMounted,
  onUpdated,
  provide,
  shallowRef,
  Teleport,
  watch,
  type Component,
  type ComponentObjectPropsOptions,
  type ComponentPublicInstance,
  type InjectionKey,
  type SetupContext,
  type ShallowRef,
  type VNode,
  type VNodeChild,
} from "vue";

export interface RefObject<T> {
  current: T;
}
export type MutableRefObject<T> = RefObject<T>;
export type Dispatch<T> = (next: T | ((previous: T) => T)) => void;
export type DependencyList = readonly unknown[];
type Cleanup = void | (() => void);
type EffectCallback = () => Cleanup;

interface Effect {
  /** The dependencies it last ran with. */
  deps: DependencyList | undefined;
  cleanup: Cleanup;
}
interface Pending {
  effect: Effect;
  run: EffectCallback;
  deps: DependencyList | undefined;
}

interface Hooks {
  slots: unknown[];
  index: number;
  /** Set while rendering: render again before handing Vue the result. */
  again: boolean;
  layout: Pending[];
  passive: Pending[];
  mounted: boolean;
}

let current: Hooks | null = null;

function hooks(): Hooks {
  if (!current) throw new Error("LiquidUI: a hook was called outside a component's render.");
  return current;
}

function slot<T>(create: () => T): T {
  const state = hooks();
  const index = state.index++;
  if (index >= state.slots.length) state.slots.push(create());
  return state.slots[index] as T;
}

const changed = (before: DependencyList | undefined, after: DependencyList | undefined) =>
  !before || !after || before.length !== after.length || before.some((value, index) => !Object.is(value, after[index]));

export function useState<T>(initial: T | (() => T)): [T, Dispatch<T>] {
  const owner = hooks();
  const held = slot(() => {
    const value = shallowRef(typeof initial === "function" ? (initial as () => T)() : initial) as ShallowRef<T>;
    const set: Dispatch<T> = (next) => {
      const value_ = typeof next === "function" ? (next as (previous: T) => T)(value.value) : next;
      if (Object.is(value_, value.value)) return;
      value.value = value_;
      // Set while it's rendering: React renders again before committing. Vue
      // won't re-run a render for a change it made itself, so do it here.
      if (current === owner) owner.again = true;
    };
    return { value, set };
  });
  return [held.value.value, held.set];
}

export function useRef<T>(initial: T): RefObject<T>;
export function useRef<T>(initial: T | null): RefObject<T | null>;
export function useRef<T = undefined>(): RefObject<T | undefined>;
export function useRef<T>(initial?: T): RefObject<T | undefined> {
  return slot(() => ({ current: initial }));
}

function effect(list: "layout" | "passive", run: EffectCallback, deps?: DependencyList): void {
  const state = hooks();
  const held = slot<Effect>(() => ({ deps: undefined, cleanup: undefined }));
  // Compared with what it last ran with, not what an abandoned render saw.
  if (!state.mounted || changed(held.deps, deps)) state[list].push({ effect: held, run, deps });
}

/** Runs after the DOM is patched and before the page is painted. */
export function useLayout(run: EffectCallback, deps?: DependencyList): void {
  effect("layout", run, deps);
}
export const useLayoutEffect = useLayout;

/** Runs after the layout effects of the same render. */
export function useEffect(run: EffectCallback, deps?: DependencyList): void {
  effect("passive", run, deps);
}

export function useMemo<T>(create: () => T, deps: DependencyList): T {
  const held = slot<{ deps: DependencyList | undefined; value: T | undefined }>(() => ({ deps: undefined, value: undefined }));
  if (changed(held.deps, deps)) {
    held.value = create();
    held.deps = deps;
  }
  return held.value as T;
}

export function useCallback<T extends (...args: never[]) => unknown>(callback: T, deps: DependencyList): T {
  return useMemo(() => callback, deps);
}

/** Stable across client updates and SSR hydration. */
export function useId(): string {
  return slot(() => `lg-${vueUseId()}`);
}

/** Lets a parent reach the component's element through a forwarded `ref`. */
export function useImperativeHandle<T>(ref: ForwardedRef<T> | undefined, create: () => T, deps?: DependencyList): void {
  useLayout(() => {
    if (!ref) return;
    const value = create();
    if (typeof ref === "function") {
      ref(value);
      return () => ref(null);
    }
    ref.current = value;
    return () => {
      ref.current = null;
    };
  }, deps);
}

export type ForwardedRef<T> = ((value: T | null) => void) | RefObject<T | null> | null;

/** A callback ref for Vue's `ref` that fills a `{ current }` the way React's object refs are. */
export function bind<T extends Element>(...refs: (ForwardedRef<T> | undefined)[]): (el: unknown) => void {
  const fill = (value: T | null) => {
    for (const ref of refs) {
      if (!ref) continue;
      if (typeof ref === "function") ref(value);
      else ref.current = value;
    }
  };
  let unfollow: (() => void) | undefined;
  return (el) => {
    unfollow?.();
    unfollow = undefined;
    const instance = el as { element?: Element | null; $el?: Element; follow?: (listener: (element: T | null) => void) => () => void } | null;
    if (typeof Element !== "undefined" && el instanceof Element) return fill(el as T);
    if (instance?.follow) {
      // One of these components: it says which element is its once its effects have run.
      unfollow = instance.follow(fill);
      return fill((instance.element ?? null) as T | null);
    }
    fill((instance?.$el ?? null) as T | null);
  };
}

// ---------------------------------------------------------------- context

export interface Context<T> {
  key: InjectionKey<ShallowRef<T>>;
  fallback: T;
  Provider: ReturnType<typeof defineComponent>;
}

export function createContext<T>(fallback: T): Context<T> {
  const key: InjectionKey<ShallowRef<T>> = Symbol("lg-context");
  const Provider = defineComponent({
    name: "LgProvider",
    props: { value: { type: null, required: true } },
    setup(props, { slots }) {
      const value = shallowRef(props.value as T);
      watch(
        () => props.value as T,
        (next) => {
          value.value = next;
        },
        { flush: "sync" },
      );
      provide(key, value);
      return () => slots.default?.();
    },
  });
  return { key, fallback, Provider };
}

export function useContext<T>(context: Context<T>): T {
  // Read while rendering: a change to the provided value renders this again.
  const provided = inject(context.key, null);
  return provided ? provided.value : context.fallback;
}

/** Renders `children` into `container`, as React's `createPortal`. */
export function createPortal(children: VNodeChild, container: Element | string, key?: string | number): VNode {
  return h(Teleport, { to: container, key }, [children as VNode]);
}

// ---------------------------------------------------------------- components

/** Sets up a component's hooks: call from `setup`. */
function setupHooks(): Hooks {
  const state: Hooks = { slots: [], index: 0, again: false, layout: [], passive: [], mounted: false };
  const flush = () => {
    const run = (list: Pending[]) => {
      for (const { effect, run, deps } of list.splice(0)) {
        if (typeof effect.cleanup === "function") effect.cleanup();
        effect.deps = deps;
        effect.cleanup = run();
      }
    };
    run(state.layout);
    run(state.passive);
  };
  onMounted(() => {
    state.mounted = true;
    flush();
  });
  onUpdated(flush);
  onBeforeUnmount(() => {
    for (const held of state.slots) {
      const effect = held as Partial<Effect>;
      if (effect && typeof effect === "object" && "cleanup" in effect && typeof effect.cleanup === "function") {
        effect.cleanup();
        effect.cleanup = undefined;
      }
    }
  });
  return state;
}

/** Renders with the component's hooks current, again while the render sets its own state. */
function renderWith(state: Hooks, name: string, render: () => VNodeChild): VNode {
  const before = current;
  current = state;
  try {
    let output: VNodeChild;
    let rounds = 0;
    do {
      state.again = false;
      state.index = 0;
      state.layout.length = 0;
      state.passive.length = 0;
      output = render();
      if (++rounds > 25) throw new Error(`LiquidUI: ${name} set its state while rendering too many times.`);
    } while (state.again);
    return output as VNode;
  } finally {
    current = before;
  }
}

export type Props = Record<string, unknown>;

/**
 * Defines a Vue component whose render may call the hooks above. `render`
 * gets the props, merged with the attributes it was given (`class`, `style`,
 * listeners and the rest), and the component's slots as `children`.
 */
/** How a component is typed for JSX and templates: by the props it takes. */
export type LiquidComponent<P, E = never> = new () =>
  ComponentPublicInstance<P & { children?: ReactNode; key?: string | number; ref?: unknown }> &
  { readonly element: E | null };

export function component<P extends object>(
  name: string,
  props: Record<string, unknown>,
  render: (props: P & Props, context: SetupContext & { children: VNodeChild }) => VNodeChild,
  options: { emits?: string[]; inheritAttrs?: boolean } = {},
): LiquidComponent<P> {
  return defineComponent({
    name,
    props: props as ComponentObjectPropsOptions,
    emits: options.emits,
    inheritAttrs: options.inheritAttrs ?? false,
    setup(rawProps, context) {
      const state = setupHooks();
      return () =>
        renderWith(state, name, () => {
          const merged = { ...context.attrs, ...rawProps } as P & Props;
          if ("class" in merged) {
            (merged as Props).className = (merged as Props).class;
            delete (merged as Props).class;
          }
          const children = context.slots.default?.();
          if (present(children)) (merged as Props).children = children;
          return render(merged, { ...context, attrs: context.attrs, slots: context.slots, children } as SetupContext & { children: VNodeChild });
        });
    },
  }) as unknown as LiquidComponent<P>;
}

// ---------------------------------------------------------------- React's names, on Vue

/** Anything a component can render: what React calls a node. */
export type ReactNode = VNodeChild;
export type JSXElement = VNode;
export type ReactElement<_P = unknown> = VNode;
export type { VNode };
export type CSSProperties = Record<string, string | number | undefined>;
/** A component or a tag name, for what an item renders as. */
export type ElementType = Component | string;
/** The attributes of an element: loose, as Vue checks them at runtime. */
export interface HTMLAttributes<_T = Element> {
  [attribute: string]: any;
}
export type ButtonHTMLAttributes<T = HTMLButtonElement> = HTMLAttributes<T>;
export type InputHTMLAttributes<T = HTMLInputElement> = HTMLAttributes<T>;
export type SelectHTMLAttributes<T = HTMLSelectElement> = HTMLAttributes<T>;
export type DialogHTMLAttributes<T = HTMLDialogElement> = HTMLAttributes<T>;
export type AnchorHTMLAttributes<T = HTMLAnchorElement> = HTMLAttributes<T>;
export type KeyboardEvent<_T = Element> = globalThis.KeyboardEvent;
export type MouseEvent<_T = Element> = globalThis.MouseEvent;
export type PointerEvent<_T = Element> = globalThis.PointerEvent;
export type FocusEvent<_T = Element> = globalThis.FocusEvent;
export type ChangeEvent<_T = Element> = Event;
export type FormEvent<_T = Element> = Event;

export const isValidElement = (value: unknown): value is VNode => isVNode(value);
export const cloneElement = (element: VNode, props?: Record<string, unknown>): VNode => cloneVNode(element, props ?? null, true);

/** Whether rendered content holds anything: Vue's slots give an empty list, or comments, where React has nothing. */
export function present(children: unknown): boolean {
  if (children == null || children === false || children === "") return false;
  if (Array.isArray(children)) return children.some(present);
  if (isVNode(children)) {
    if (children.type === Comment) return false;
    if (children.type === Text) return present(children.children);
    return true;
  }
  return true;
}

export const Children = {
  toArray(children: unknown): VNodeChild[] {
    const out: VNodeChild[] = [];
    const walk = (node: unknown) => {
      if (Array.isArray(node)) node.forEach(walk);
      else if (present(node)) out.push(node as VNodeChild);
    };
    walk(children);
    return out;
  },
  only(children: unknown): VNode {
    const list = Children.toArray(children);
    if (list.length !== 1 || !isVNode(list[0])) throw new Error("LiquidUI: expected exactly one element.");
    return list[0];
  },
};

/** What an element was given to hold: a component's default slot, or an element's children. */
export function childrenOf(element: VNode): VNodeChild {
  const held = element.children as unknown;
  if (held && typeof held === "object" && !Array.isArray(held) && typeof (held as { default?: unknown }).default === "function") {
    return (held as { default: () => VNodeChild }).default();
  }
  return held as VNodeChild;
}

/** Vue renders on its own schedule: the update is made now and the DOM follows on the next tick. */
export function flushSync<T>(update: () => T): T {
  return update();
}

export interface Spec {
  /** Its props, other than booleans. Undeclared ones still reach it, as attributes. */
  props?: readonly string[];
  /** Props that are on or off: `<Switch disabled>` in a template sets them. */
  booleans?: readonly string[];
  /** Props that `v-model` sets, each with the callback that reports a change: `{ checked: "onCheckedChange" }`. The first is plain `v-model`. */
  models?: Readonly<Record<string, string>>;
}

function parseStyle(text: string): CSSProperties {
  const out: CSSProperties = {};
  for (const declaration of text.split(";")) {
    const colon = declaration.indexOf(":");
    if (colon < 0) continue;
    const key = declaration.slice(0, colon).trim();
    if (key) out[key.startsWith("--") ? key : camel(key)] = declaration.slice(colon + 1).trim();
  }
  return out;
}

const camel = (name: string) => name.replace(/-(\w)/g, (_, letter: string) => letter.toUpperCase());

/**
 * A component written as a React `forwardRef` render function is: given its
 * props (attributes and slot content included, `class` as `className`, the
 * default slot as `children`) and a ref to fill with the element it hands its
 * parent. A parent's Vue `ref` on it reaches that element as `.element`.
 */
export function forwardRef<P = Props, E = Element>(
  name: string,
  spec: Spec,
  render: (props: P & Props, ref: RefObject<E | null>, context: SetupContext) => VNodeChild,
): LiquidComponent<P & { modelValue?: unknown }, E> {
  const models = Object.entries(spec.models ?? {});
  const declared: Record<string, unknown> = {};
  // A hyphenated name, as aria-label, stays an attribute: Vue would make a prop of it camelCase.
  for (const key of spec.props ?? []) if (!key.includes("-")) declared[key] = { type: null, default: undefined };
  for (const key of spec.booleans ?? []) declared[key] = { type: Boolean, default: undefined };
  if (models.length) declared.modelValue = { type: null, default: undefined };
  for (const [model, callback] of models) {
    declared[model] ??= { type: null, default: undefined };
    declared[callback] ??= { type: Function, default: undefined };
  }
  return defineComponent({
    name,
    props: declared as ComponentObjectPropsOptions,
    emits: models.length ? ["update:modelValue", ...models.map(([model]) => `update:${model}`)] : [],
    inheritAttrs: false,
    setup(rawProps, context) {
      // The element it hands its parent. Vue fills a parent's ref as it patches, before
      // this one's effects say what that element is: so a parent's ref is told again then.
      const listeners = new Set<(element: E | null) => void>();
      let element: E | null = null;
      const handle = {
        get current() {
          return element;
        },
        set current(next: E | null) {
          element = next;
          for (const listener of listeners) listener(next);
        },
      } as RefObject<E | null>;
      context.expose({
        get element() {
          return element;
        },
        follow(listener: (element: E | null) => void) {
          listeners.add(listener);
          return () => listeners.delete(listener);
        },
      });
      const state = setupHooks();
      // A change reported by a model's callback also updates `v-model`. Made once, so effects that depend on it don't run again.
      const reporters = Object.fromEntries(
        models.map(([model, callback], index) => [
          callback,
          (value: unknown) => {
            ((rawProps as Props)[callback] as ((value: unknown) => void) | undefined)?.(value);
            context.emit(`update:${model}`, value);
            if (index === 0) context.emit("update:modelValue", value);
          },
        ]),
      );
      return () =>
        renderWith(state, name, () => {
          const props: Props = {};
          for (const [key, value] of Object.entries(context.attrs)) props[key.includes("-") && !key.startsWith("data-") && !key.startsWith("aria-") ? camel(key) : key] = value;
          for (const [key, value] of Object.entries(rawProps)) if (value !== undefined) props[key] = value;
          // A template's `style="…"` comes as text; the controls spread it into an object.
          if (typeof props.style === "string") props.style = parseStyle(props.style);
          else if (Array.isArray(props.style)) props.style = Object.assign({}, ...props.style.map((part: unknown) => (typeof part === "string" ? parseStyle(part) : part)));
          // A number for a length, as React takes it.
          if (props.style && typeof props.style === "object") props.style = px(props.style as CSSProperties);
          if ("class" in props) {
            props.className = props.class;
            delete props.class;
          }
          if (models.length) {
            const [primary] = models[0]!;
            if (props[primary] === undefined && props.modelValue !== undefined) props[primary] = props.modelValue;
            delete props.modelValue;
            delete props.modelModifiers;
            for (const [model, callback] of models) {
              delete props[`${model}Modifiers`];
              props[callback] = reporters[callback];
            }
          }
          const children = context.slots.default?.();
          if (present(children)) props.children = children;
          // A prop that takes something to render can be given as a slot of its name: <template #icon>.
          for (const key of spec.props ?? []) if (props[key] === undefined && context.slots[key]) props[key] = context.slots[key]!();
          return render(props as P & Props, handle, context);
        });
    },
  }) as unknown as LiquidComponent<P & { modelValue?: unknown }, E>;
}

const unitless = new Set([
  "animationIterationCount", "aspectRatio", "borderImageOutset", "borderImageSlice", "borderImageWidth",
  "columnCount", "fillOpacity", "flex", "flexGrow", "flexShrink", "floodOpacity", "fontWeight",
  "gridArea", "gridColumn", "gridColumnEnd", "gridColumnSpan", "gridColumnStart",
  "gridRow", "gridRowEnd", "gridRowSpan", "gridRowStart", "lineClamp", "lineHeight",
  "opacity", "order", "orphans", "scale", "stopOpacity", "strokeDasharray", "strokeDashoffset",
  "strokeMiterlimit", "strokeOpacity", "strokeWidth", "tabSize", "widows", "zIndex", "zoom",
]);

/** Add px to numeric lengths when a component gets a style object. */
export function px(style: CSSProperties | undefined): CSSProperties | undefined {
  if (!style) return style;
  const out: CSSProperties = {};
  for (const [key, value] of Object.entries(style)) {
    const property = camel(key.replace(/^(Webkit|Moz|ms|O)([A-Z])/, (_, _prefix, first: string) => first.toLowerCase()));
    out[key] = typeof value === "number" && value !== 0 && !key.startsWith("--") && !unitless.has(property) ? `${value}px` : value;
  }
  return out;
}

/** Reconcile a field's Vue state after the browser has processed form.reset(). */
export function useFormReset<T>(
  field: RefObject<HTMLInputElement | HTMLSelectElement | null>,
  value: T,
  initial: T,
  setValue: (next: T) => void,
): void {
  const latest = useRef({ value, initial, setValue });
  latest.current = { value, initial, setValue };
  useEffect(() => {
    const element = field.current;
    const form = element?.form;
    if (!form) return;
    let timer = 0;
    const reset = (event: Event) => {
      clearTimeout(timer);
      timer = window.setTimeout(() => {
        if (event.defaultPrevented) return;
        const { value, initial, setValue } = latest.current;
        if (!Object.is(value, initial)) setValue(initial);
        void nextTick(() => {
          if (field.current !== element) return;
          const value = latest.current.value;
          if (typeof value === "boolean" && element instanceof HTMLInputElement) element.checked = value;
          else element.value = String(value ?? "");
        });
      });
    };
    form.addEventListener("reset", reset);
    return () => {
      clearTimeout(timer);
      form.removeEventListener("reset", reset);
    };
  }, [field]);
}

/**
 * Keeps a controlled field showing the value it's given, as React does: a
 * change the owner doesn't take is undone once Vue has applied what it did
 * take. Call what it returns from the field's input or change listener.
 */
export function useKept(field: RefObject<HTMLInputElement | HTMLSelectElement | null>, value: unknown, property: "value" | "checked" = "value"): () => void {
  const latest = useRef(value);
  latest.current = value;
  return useCallback(() => {
    if (latest.current === undefined) return;
    void nextTick(() => {
      const element = field.current as (HTMLInputElement & HTMLSelectElement) | null;
      const want = latest.current;
      if (!element || want === undefined) return;
      if (property === "checked") {
        if (element.checked !== !!want) element.checked = !!want;
      } else if (element.value !== String(want ?? "")) element.value = String(want ?? "");
    });
  }, [field, property]);
}
