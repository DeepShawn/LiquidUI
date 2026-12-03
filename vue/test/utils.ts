// Testing Library for these tests, on Vue.
//
// The tests were written against React Testing Library, where an event's
// update is in the DOM by the time it returns. Vue applies updates on the
// next tick, so here rendering, events and `act` are awaited, and each waits
// until Vue has applied what it set off.
import { fireEvent as dom } from "@testing-library/dom";
import { screen, within, waitFor } from "@testing-library/dom";
import { vi } from "vitest";
import { cloneVNode, createApp, defineComponent, getCurrentInstance, isVNode, nextTick, shallowRef, type ComponentInternalInstance, type VNode } from "vue";

export { screen, within, waitFor };

// Each render's container is in the page before anything is mounted in it, as
// React Testing Library's is: put there after, the page would see its content
// arrive all at once, which the glass reads as what's behind it changing.
const mounted = new Set<{ unmount(): void; container: HTMLElement; own: boolean }>();

/** Unmounts what was rendered and takes its containers out of the page. */
export function cleanup(): void {
  for (const entry of mounted) {
    entry.unmount();
    if (entry.own) entry.container.remove();
  }
  mounted.clear();
}
export { bind } from "../src/internal/hooks";

/** Until Vue has applied every update that's queued, and the effects those set off. */
export async function settle(): Promise<void> {
  for (let i = 0; i < 4; i++) await nextTick();
}

export interface Rendered {
  container: HTMLElement;
  baseElement: HTMLElement;
  /** Renders it again with new props: what's the same component keeps its state. */
  rerender(ui: VNode): Promise<void>;
  unmount(): void;
}

// JSX written in a test is made outside any component's render, so Vue knows
// no owner for its refs and would skip them: the root claims them. And a
// test may render the same JSX twice, which Vue can't mount again as it is:
// each render takes a fresh copy.
function own(node: unknown, owner: ComponentInternalInstance): unknown {
  if (Array.isArray(node)) return node.map((child) => own(child, owner));
  if (!isVNode(node)) return node;
  const copy = cloneVNode(node);
  const refs = copy.ref as unknown;
  for (const ref of Array.isArray(refs) ? refs : refs ? [refs] : []) if (!(ref as { i: unknown }).i) (ref as { i: unknown }).i = owner;
  if (Array.isArray(copy.children)) copy.children = own(copy.children, owner) as typeof copy.children;
  return copy;
}

/** Renders `ui`, as JSX, into the page. */
export async function render(ui: VNode, options: { container?: HTMLElement } = {}): Promise<Rendered> {
  const current = shallowRef(ui);
  const own_ = !options.container;
  const container = options.container ?? document.body.appendChild(document.createElement("div"));
  const app = createApp(
    defineComponent({
      name: "TestRoot",
      setup() {
        const owner = getCurrentInstance()!;
        return () => own(current.value, owner) as VNode;
      },
    }),
  );
  // Mounted into an element of its own, in the container, so a second render into the same container sits beside it.
  const host = container.appendChild(document.createElement("div"));
  app.mount(host);
  const entry = {
    container,
    own: own_,
    unmount() {
      app.unmount();
      host.remove();
    },
  };
  mounted.add(entry);
  await settle();
  return {
    container: host,
    baseElement: document.body,
    async rerender(next) {
      current.value = next;
      await settle();
    },
    unmount() {
      entry.unmount();
      mounted.delete(entry);
    },
  };
}

// Vue drops an event that bubbles to a listener attached no earlier than the
// event, by Date.now(). On a stopped clock every listener is "as old" as every
// event, so the clock moves on a millisecond before each one.
function tick(): void {
  if (vi.isFakeTimers()) vi.setSystemTime(Date.now() + 1);
}

type Events = typeof dom;
type Fire = { [K in keyof Events]: (...args: Parameters<Events[K]>) => Promise<boolean> } & ((element: Element | Node | Document | Window, event: Event) => Promise<boolean>);

/** `fireEvent.click(element)` and the rest, each awaited until Vue has applied what it changed. */
export const fireEvent: Fire = new Proxy(
  (async (element: Element, event: Event) => {
    tick();
    const result = (dom as unknown as (element: Element, event: Event) => boolean)(element, event);
    await settle();
    return result;
  }) as unknown as Fire,
  {
    get(_, name: string) {
      const fire = (dom as unknown as Record<string, (element: unknown, init?: object) => unknown>)[name];
      if (typeof fire !== "function") return undefined;
      return async (element: unknown, init?: object) => {
        tick();
        // Whether the event went unprevented, as React Testing Library reports it.
        const result = fire(element, init) as boolean;
        await settle();
        return result;
      };
    },
  },
);

/** Runs `work`, then waits until Vue has applied what it changed. */
export async function act<T>(work: () => T | Promise<T>): Promise<T> {
  const result = await work();
  await settle();
  return result;
}

/** A ref object, as React's `createRef`: give it to `ref={bind(ref)}`. */
export function createRef<T>(): { current: T | null } {
  return { current: null };
}
