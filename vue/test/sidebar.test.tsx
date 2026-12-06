import { defineComponent, h } from "vue";
import { act, fireEvent, render, screen } from "./utils";
import { component, type ReactNode } from "../src/internal/hooks";
import { afterEach, expect, test, vi } from "vitest";

import {
  Sidebar,
  SidebarContent,
  SidebarGroup,
  SidebarGroupAction,
  SidebarGroupContent,
  SidebarGroupLabel,
  SidebarHeader,
  SidebarInset,
  SidebarMenu,
  SidebarMenuAction,
  SidebarMenuBadge,
  SidebarMenuButton,
  SidebarMenuItem,
  SidebarMenuSub,
  SidebarMenuSubButton,
  SidebarMenuSubItem,
  SidebarProvider,
  SidebarTrigger,
  useSidebar,
  type SidebarProps,
  type SidebarProviderProps,
} from "../src";

const rows = (
  <SidebarContent>
    <SidebarGroup>
      <SidebarGroupLabel>Mail</SidebarGroupLabel>
      <SidebarGroupContent>
        <SidebarMenu>
          <SidebarMenuItem>
            <SidebarMenuButton value="inbox" tooltip="Inbox">
              Inbox
            </SidebarMenuButton>
            <SidebarMenuBadge>12</SidebarMenuBadge>
          </SidebarMenuItem>
          <SidebarMenuItem>
            <SidebarMenuButton value="sent">Sent</SidebarMenuButton>
          </SidebarMenuItem>
        </SidebarMenu>
      </SidebarGroupContent>
    </SidebarGroup>
    <SidebarGroup>
      <SidebarGroupLabel>More</SidebarGroupLabel>
      <SidebarGroupContent>
        <SidebarMenu>
          <SidebarMenuItem>
            <SidebarMenuButton value="help" render={<a href="/help" />}>
              Help
            </SidebarMenuButton>
          </SidebarMenuItem>
        </SidebarMenu>
      </SidebarGroupContent>
    </SidebarGroup>
  </SidebarContent>
);

const App = component("App", {}, ({ provider, children = rows, ...props }: SidebarProps & { provider?: SidebarProviderProps; children?: ReactNode }) => (
  <SidebarProvider {...provider}>
    <Sidebar aria-label="Mailboxes" {...props}>
      {children}
    </Sidebar>
    <SidebarInset>
      <SidebarTrigger />
    </SidebarInset>
  </SidebarProvider>
));

const room = () => document.querySelector(".lg-sidebar")!;
const trigger = () => screen.getByRole("button", { name: "Toggle Sidebar" });

afterEach(() => {
  vi.restoreAllMocks();
  vi.unstubAllGlobals();
});

test("lists its rows under their headings, and marks the one that's open", async () => {
  await render(<App defaultValue="inbox" />);
  expect(screen.getByRole("navigation", { name: "Mailboxes" })).toBeTruthy();
  expect(screen.getByText("Mail")).toBeTruthy();
  expect(screen.getByText("12").className).toContain("lg-sidebar-menu-badge");
  expect(screen.getByRole("button", { name: "Inbox" }).getAttribute("aria-current")).toBe("page");
  expect(screen.getByRole("button", { name: "Sent" }).getAttribute("aria-current")).toBeNull();
});

test("draws a row as the element it's given", async () => {
  await render(<App />);
  const help = screen.getByRole("link", { name: "Help" });
  expect(help.getAttribute("href")).toBe("/help");
  expect(help.className).toContain("lg-sidebar-menu-button");
});

test("keeps the named slots of a custom row when replacing its label", async () => {
  const Link = defineComponent({
    setup(_, { slots }) {
      return () => h("a", { href: "/help" }, [slots.default?.(), slots.badge?.()]);
    },
  });
  const link = h(Link, null, {
    default: () => "Original",
    badge: () => h("span", { "aria-hidden": "true" }, "New"),
  });
  await render(<App><SidebarMenuButton render={link}>Help</SidebarMenuButton></App>);
  const row = screen.getByRole("link", { name: "Help" });
  expect(row.textContent).toBe("HelpNew");
  expect(row.classList.contains("lg-sidebar-menu-button")).toBe(true);
});

test("a link supplied through the render slot can keep the selection on the current row", async () => {
  await render(
    <App defaultValue="inbox">
      <SidebarMenuButton value="inbox">Inbox</SidebarMenuButton>
      {h(SidebarMenuButton, { value: "help" }, {
        render: () => <a href="/help" onClick={(event: Event) => event.preventDefault()}>Help</a>,
      })}
    </App>,
  );
  const help = screen.getByRole("link", { name: "Help" });
  await fireEvent.click(help);
  expect(help.classList.contains("lg-sidebar-menu-button")).toBe(true);
  expect(help.hasAttribute("data-active")).toBe(false);
  expect(screen.getByRole("button", { name: "Inbox" }).hasAttribute("data-active")).toBe(true);
});

test("opens the row that's pressed", async () => {
  const changed = vi.fn();
  await render(<App defaultValue="inbox" onValueChange={changed} />);
  await fireEvent.click(screen.getByRole("button", { name: "Sent" }));
  expect(changed).toHaveBeenCalledWith("sent");
  expect(screen.getByRole("button", { name: "Sent" }).getAttribute("aria-current")).toBe("page");
  await fireEvent.click(screen.getByRole("link", { name: "Help" }));
  expect(screen.getByRole("link", { name: "Help" }).getAttribute("aria-current")).toBe("page");
});

test("leaves the open row to its owner when controlled", async () => {
  const changed = vi.fn();
  await render(<App value="inbox" onValueChange={changed} />);
  await fireEvent.click(screen.getByRole("button", { name: "Sent" }));
  expect(changed).toHaveBeenCalledWith("sent");
  expect(screen.getByRole("button", { name: "Inbox" }).getAttribute("aria-current")).toBe("page");
});

test("marks a row open by isActive, without a value", async () => {
  await render(
    <Sidebar>
      <SidebarMenu>
        <SidebarMenuItem>
          <SidebarMenuButton isActive>Here</SidebarMenuButton>
        </SidebarMenuItem>
      </SidebarMenu>
    </Sidebar>,
  );
  expect(screen.getByRole("button", { name: "Here" }).getAttribute("aria-current")).toBe("page");
});

test("moves between rows with the arrows, across groups", async () => {
  await render(<App />);
  const inbox = screen.getByText("Inbox");
  const sent = screen.getByText("Sent");
  const help = screen.getByText("Help");
  inbox.focus();
  await fireEvent.keyDown(inbox, { key: "ArrowDown" });
  expect(document.activeElement).toBe(sent);
  await fireEvent.keyDown(sent, { key: "ArrowDown" });
  expect(document.activeElement).toBe(help);
  await fireEvent.keyDown(help, { key: "ArrowDown" });
  expect(document.activeElement).toBe(help);
  await fireEvent.keyDown(help, { key: "Home" });
  expect(document.activeElement).toBe(inbox);
  await fireEvent.keyDown(inbox, { key: "End" });
  expect(document.activeElement).toBe(help);
  await fireEvent.keyDown(help, { key: "ArrowUp" });
  expect(document.activeElement).toBe(sent);
});

test("starts open, and its trigger shows and hides it", async () => {
  const changed = vi.fn();
  await render(<App provider={{ onOpenChange: changed }} />);
  expect(room().getAttribute("data-state")).toBe("expanded");
  expect(room().getAttribute("data-collapsible")).toBe("offcanvas");
  expect(trigger().getAttribute("aria-expanded")).toBe("true");
  expect(trigger().getAttribute("aria-controls")).toBe(screen.getByRole("navigation").id);
  await fireEvent.click(trigger());
  expect(changed).toHaveBeenLastCalledWith(false);
  expect(room().getAttribute("data-state")).toBe("collapsed");
  expect(trigger().getAttribute("aria-expanded")).toBe("false");
  await fireEvent.click(trigger());
  expect(room().getAttribute("data-state")).toBe("expanded");
});

test("starts closed with defaultOpen false", async () => {
  await render(<App provider={{ defaultOpen: false }} />);
  expect(room().getAttribute("data-state")).toBe("collapsed");
});

test("leaves whether it's open to its owner when controlled", async () => {
  const changed = vi.fn();
  await render(<App provider={{ open: true, onOpenChange: changed }} />);
  await fireEvent.click(trigger());
  expect(changed).toHaveBeenCalledWith(false);
  expect(room().getAttribute("data-state")).toBe("expanded");
});

test("⌘B and Ctrl+B show and hide it, and no other chord does", async () => {
  await render(<App />);
  await fireEvent.keyDown(window, { key: "b", metaKey: true });
  expect(room().getAttribute("data-state")).toBe("collapsed");
  await fireEvent.keyDown(window, { key: "B", ctrlKey: true });
  expect(room().getAttribute("data-state")).toBe("expanded");
  await fireEvent.keyDown(window, { key: "b" });
  await fireEvent.keyDown(window, { key: "b", metaKey: true, shiftKey: true });
  expect(room().getAttribute("data-state")).toBe("expanded");
});

test("takes another shortcut, or none", async () => {
  const { unmount } = await render(<App provider={{ shortcut: "\\" }} />);
  await fireEvent.keyDown(window, { key: "b", metaKey: true });
  expect(room().getAttribute("data-state")).toBe("expanded");
  await fireEvent.keyDown(window, { key: "\\", metaKey: true });
  expect(room().getAttribute("data-state")).toBe("collapsed");
  unmount();
  await render(<App provider={{ shortcut: false }} />);
  await fireEvent.keyDown(window, { key: "b", metaKey: true });
  expect(room().getAttribute("data-state")).toBe("expanded");
});

test("useSidebar reaches the provider, and throws without one", async () => {
  const Probe = () => {
    const { state, toggleSidebar } = useSidebar();
    return <button onClick={toggleSidebar}>{state}</button>;
  };
  await render(
    <SidebarProvider>
      <Probe />
    </SidebarProvider>,
  );
  await fireEvent.click(screen.getByRole("button", { name: "expanded" }));
  expect(screen.getByRole("button", { name: "collapsed" })).toBeTruthy();
  vi.spyOn(console, "error").mockImplementation(() => {});
  await expect(render(<Probe />)).rejects.toThrow(/SidebarProvider/);
});

test("stays open when it doesn't collapse, or has no provider", async () => {
  await render(<App collapsible="none" />);
  await fireEvent.click(trigger());
  expect(room().getAttribute("data-state")).toBe("expanded");
  expect(room().getAttribute("data-collapsible")).toBe("none");
  await render(<Sidebar aria-label="Alone">{rows}</Sidebar>);
  expect(screen.getByRole("navigation", { name: "Alone" }).parentElement!.getAttribute("data-collapsible")).toBe("none");
});

test("down to its icons, a row's tooltip names it while the pointer or the keyboard is on it", async () => {
  await render(<App collapsible="icon" provider={{ defaultOpen: false }} />);
  expect(room().getAttribute("data-collapsible")).toBe("icon");
  expect(room().getAttribute("data-state")).toBe("collapsed");
  const inbox = screen.getByRole("button", { name: "Inbox" });
  expect(screen.queryByRole("tooltip")).toBeNull();
  await fireEvent.pointerEnter(inbox);
  expect(screen.getByRole("tooltip").textContent).toBe("Inbox");
  await fireEvent.pointerLeave(inbox);
  expect(screen.queryByRole("tooltip")).toBeNull();
  await fireEvent.focus(inbox);
  expect(screen.getByRole("tooltip")).toBeTruthy();
  await fireEvent.blur(inbox);
  // Open, the label is there to read.
  await fireEvent.click(trigger());
  await fireEvent.pointerEnter(inbox);
  expect(screen.queryByRole("tooltip")).toBeNull();
});

const nested = (
  <SidebarContent>
    <SidebarGroup collapsible>
      <SidebarGroupLabel>Playlists</SidebarGroupLabel>
      <SidebarGroupAction aria-label="New Playlist">+</SidebarGroupAction>
      <SidebarGroupContent>
        <SidebarMenu>
          <SidebarMenuItem collapsible defaultOpen={false}>
            <SidebarMenuButton>Focus</SidebarMenuButton>
            <SidebarMenuAction aria-label="Share Focus" showOnHover>
              s
            </SidebarMenuAction>
            <SidebarMenuSub>
              <SidebarMenuSubItem>
                <SidebarMenuSubButton value="deep">Deep Work</SidebarMenuSubButton>
              </SidebarMenuSubItem>
            </SidebarMenuSub>
          </SidebarMenuItem>
          <SidebarMenuItem>
            <SidebarMenuButton value="all">All</SidebarMenuButton>
          </SidebarMenuItem>
        </SidebarMenu>
      </SidebarGroupContent>
    </SidebarGroup>
  </SidebarContent>
);

const closed = (name: string) => !!screen.getByText(name).closest("[data-lg-collapsed]");

test("a collapsible group's label shows and hides its content", async () => {
  const added = vi.fn();
  await render(<App>{nested}</App>);
  const label = screen.getByRole("button", { name: "Playlists" });
  expect(label.getAttribute("aria-expanded")).toBe("true");
  expect(document.getElementById(label.getAttribute("aria-controls")!)).toBeTruthy();
  expect(closed("All")).toBe(false);
  await fireEvent.click(label);
  expect(label.getAttribute("aria-expanded")).toBe("false");
  expect(closed("All")).toBe(true);
  screen.getByRole("button", { name: "New Playlist" }).onclick = added;
  await fireEvent.click(screen.getByRole("button", { name: "New Playlist" }));
  expect(added).toHaveBeenCalled();
  expect(label.getAttribute("aria-expanded")).toBe("false");
});

test("a row that holds others shows them on → and a press, hides them on ←, and ← from one of them goes back to it", async () => {
  const changed = vi.fn();
  await render(<App onValueChange={changed}>{nested}</App>);
  const focus = screen.getByText("Focus");
  const deep = screen.getByText("Deep Work");
  expect(focus.getAttribute("aria-expanded")).toBe("false");
  expect(closed("Deep Work")).toBe(true);
  focus.focus();
  // Closed, its rows are passed over.
  await fireEvent.keyDown(focus, { key: "ArrowDown" });
  expect(document.activeElement).toBe(screen.getByText("All"));
  await fireEvent.keyDown(focus, { key: "ArrowRight" });
  expect(focus.getAttribute("aria-expanded")).toBe("true");
  expect(closed("Deep Work")).toBe(false);
  focus.focus();
  await fireEvent.keyDown(focus, { key: "ArrowDown" });
  expect(document.activeElement).toBe(deep);
  await fireEvent.keyDown(deep, { key: "ArrowLeft" });
  expect(document.activeElement).toBe(focus);
  await fireEvent.keyDown(focus, { key: "ArrowLeft" });
  expect(focus.getAttribute("aria-expanded")).toBe("false");
  await fireEvent.click(focus);
  expect(focus.getAttribute("aria-expanded")).toBe("true");
  await fireEvent.click(deep);
  expect(changed).toHaveBeenCalledWith("deep");
  expect(deep.getAttribute("aria-current")).toBe("page");
  // Its chevron is named by the row, and does the same.
  const chevron = screen.getAllByRole("button", { name: "Focus" }).find((button) => button !== focus)!;
  await fireEvent.click(chevron);
  expect(focus.getAttribute("aria-expanded")).toBe("false");
  expect(screen.getByRole("button", { name: "Share Focus" }).getAttribute("data-hover")).toBe("");
});

test("a row's own open state can be controlled", async () => {
  const changed = vi.fn();
  await render(
    <Sidebar>
      <SidebarMenu>
        <SidebarMenuItem collapsible open={false} onOpenChange={changed}>
          <SidebarMenuButton>Focus</SidebarMenuButton>
          <SidebarMenuSub>
            <SidebarMenuSubItem>
              <SidebarMenuSubButton>Deep Work</SidebarMenuSubButton>
            </SidebarMenuSubItem>
          </SidebarMenuSub>
        </SidebarMenuItem>
      </SidebarMenu>
    </Sidebar>,
  );
  await fireEvent.click(screen.getByText("Focus"));
  expect(changed).toHaveBeenCalledWith(true);
  expect(closed("Deep Work")).toBe(true);
});

test("gives the keyboard to its trigger when it goes off the edge with it", async () => {
  await render(<App />);
  screen.getByText("Sent").focus();
  await fireEvent.keyDown(window, { key: "b", metaKey: true });
  expect(document.activeElement).toBe(trigger());
});

test("in a narrow provider it lies over the content, closed, and Escape, its scrim or a row closes it", async () => {
  vi.spyOn(HTMLElement.prototype, "offsetWidth", "get").mockReturnValue(400);
  await render(<App />);
  expect(room().hasAttribute("data-mobile")).toBe(true);
  expect(room().getAttribute("data-state")).toBe("collapsed");
  trigger().focus();
  await fireEvent.click(trigger());
  expect(room().getAttribute("data-state")).toBe("expanded");
  expect(trigger().getAttribute("aria-expanded")).toBe("true");
  expect(screen.getByRole("navigation").contains(document.activeElement)).toBe(true);
  await act(async () => void await fireEvent.keyDown(document, { key: "Escape" }));
  expect(room().getAttribute("data-state")).toBe("collapsed");
  expect(document.activeElement).toBe(trigger());
  await fireEvent.click(trigger());
  await fireEvent.click(document.querySelector(".lg-sidebar-scrim")!);
  expect(room().getAttribute("data-state")).toBe("collapsed");
  await fireEvent.click(trigger());
  await fireEvent.click(screen.getByText("Sent"));
  expect(room().getAttribute("data-state")).toBe("collapsed");
  expect(screen.getByText("Sent").getAttribute("aria-current")).toBe("page");
});

test("crossing its breakpoint as it's resized changes the layout at once, without the slide", async () => {
  const observers: ResizeObserverCallback[] = [];
  vi.stubGlobal(
    "ResizeObserver",
    class {
      constructor(callback: ResizeObserverCallback) {
        observers.push(callback);
      }
      observe() {}
      disconnect() {}
    },
  );
  const frames: FrameRequestCallback[] = [];
  vi.stubGlobal("requestAnimationFrame", (callback: FrameRequestCallback) => frames.push(callback));
  const width = vi.spyOn(HTMLElement.prototype, "offsetWidth", "get").mockReturnValue(900);
  await render(<App />);
  const wrapper = room().parentElement!;
  expect(room().hasAttribute("data-mobile")).toBe(false);

  width.mockReturnValue(400);
  // Vue applies the change in a microtask: still ahead of the paint, as an observer's callback runs before it.
  await act(() => {
    for (const observer of observers) observer([], {} as ResizeObserver);
  });
  expect(room().hasAttribute("data-mobile")).toBe(true);
  expect(room().getAttribute("data-state")).toBe("collapsed");
  expect(wrapper.hasAttribute("data-resizing")).toBe(true);
  frames.shift()!(0);
  frames.shift()!(0);
  expect(wrapper.hasAttribute("data-resizing")).toBe(false);

  // A resize that stays on one side of it changes nothing.
  width.mockReturnValue(380);
  for (const observer of observers) observer([], {} as ResizeObserver);
  expect(wrapper.hasAttribute("data-resizing")).toBe(false);
});

test("keeps a trigger written in the sidebar out of the panel that slides away", async () => {
  await render(
    <SidebarProvider>
      <Sidebar aria-label="Mail">
        <SidebarHeader>
          <SidebarTrigger />
        </SidebarHeader>
      </Sidebar>
      <SidebarInset />
    </SidebarProvider>,
  );
  const trigger = screen.getByRole("button", { name: "Toggle Sidebar" });
  const panel = screen.getByRole("navigation", { name: "Mail" });
  expect(panel.contains(trigger)).toBe(false);
  expect(trigger.parentElement!.className).toBe("lg-sidebar-bar");
  expect(panel.parentElement!.contains(trigger)).toBe(true);
  // Its room in the header stays.
  expect(panel.querySelector(".lg-sidebar-trigger-slot")).not.toBeNull();
  await fireEvent.click(trigger);
  expect(panel.parentElement!.getAttribute("data-state")).toBe("collapsed");
  expect(trigger.getAttribute("aria-expanded")).toBe("false");
  await fireEvent.click(trigger);
  expect(panel.parentElement!.getAttribute("data-state")).toBe("expanded");
});

test("useSidebar stays reactive when called once in setup", async () => {
  const Toggle = defineComponent({
    setup() {
      const sidebar = useSidebar();
      return () => <button onClick={sidebar.toggleSidebar}>{sidebar.state}</button>;
    },
  });
  await render(<SidebarProvider><Toggle /></SidebarProvider>);
  await fireEvent.click(screen.getByRole("button", { name: "expanded" }));
  await fireEvent.click(screen.getByRole("button", { name: "collapsed" }));
  expect(screen.getByRole("button", { name: "expanded" })).toBeTruthy();
});
