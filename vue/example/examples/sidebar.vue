<script setup lang="ts">
import { h, ref, computed } from "vue";
import {
  ScrollArea,
  SearchField,
  Sidebar,
  SidebarContent,
  SidebarFooter,
  SidebarGroup,
  SidebarGroupAction,
  SidebarGroupContent,
  SidebarGroupLabel,
  SidebarHeader,
  SidebarInset,
  SidebarMenu,
  SidebarMenuBadge,
  SidebarMenuButton,
  SidebarMenuItem,
  SidebarMenuSub,
  SidebarMenuSubButton,
  SidebarMenuSubItem,
  SidebarProvider,
  SidebarTrigger,
  Toolbar,
  ToolbarTitle,
} from "@liquidui/vue";

const Icon = ({ d }: { d: string }) =>
  h(
    "svg",
    {
      viewBox: "0 0 18 18",
      fill: "none",
      stroke: "currentColor",
      "stroke-width": "1.5",
      "stroke-linecap": "round",
      "stroke-linejoin": "round",
      "aria-hidden": "true",
    },
    [h("path", { d })],
  );
const ellipsis = h("svg", { viewBox: "0 0 16 16", fill: "currentColor", "aria-hidden": "true" }, [
  h("circle", { cx: "3", cy: "8", r: "1.4" }),
  h("circle", { cx: "8", cy: "8", r: "1.4" }),
  h("circle", { cx: "13", cy: "8", r: "1.4" }),
]);
const library = [
  { value: "recent", label: "Recently Added", d: "M9 3a6 6 0 1 0 0 12A6 6 0 0 0 9 3zM9 6v3l2 1.5" },
  {
    value: "artists",
    label: "Artists",
    d: "M9 9.5a3 3 0 1 0 0-6 3 3 0 0 0 0 6zM3.5 15c.6-2.6 2.8-4 5.5-4s4.900 1.400 5.500 4",
  },
  { value: "albums", label: "Albums", d: "M3.500 3.500h11v11h-11zM9 11a2 2 0 1 0 0-4 2 2 0 0 0 0 4z", count: 128 },
  {
    value: "songs",
    label: "Songs",
    d: "M7 13.500V4.500l7-1.500v9M7 13.500a2 2 0 1 1-4 0 2 2 0 0 1 4 0zM14 12a2 2 0 1 1-4 0 2 2 0 0 1 4 0z",
    count: 1204,
  },
];

const titles: Record<string, string> = {
  home: "Home",
  radio: "Radio",
  recent: "Recently Added",
  artists: "Artists",
  albums: "Albums",
  songs: "Songs",
  all: "All Playlists",
};

const albums = [
  { title: "Blue Hour", artist: "Nils Aster", art: "linear-gradient(160deg, #0a84ff, #5ac8fa)" },
  { title: "Paper Suns", artist: "Mira Vale", art: "linear-gradient(160deg, #ff9f0a, #ffd60a)" },
  { title: "Low Tide", artist: "The Quiet Hours", art: "linear-gradient(160deg, #30b0c7, #34c759)" },
  { title: "Night Bus", artist: "Okonkwo", art: "linear-gradient(160deg, #1c1c1e, #5e5ce6)" },
  { title: "Field Notes", artist: "Ansel Reed", art: "linear-gradient(160deg, #34c759, #a2845e)" },
  { title: "Ember", artist: "Saoirse Lund", art: "linear-gradient(160deg, #ff453a, #ff9f0a)" },
  { title: "Glasshouse", artist: "Io Park", art: "linear-gradient(160deg, #64d2ff, #bf5af2)" },
  { title: "Slow Motion", artist: "Calder", art: "linear-gradient(160deg, #ff375f, #ffd60a)" },
];

const page = ref<string | null>("home");
const shuffle = ref(false);
const toolbarItems = computed(() => [
  [
    { label: "Back", icon: h(Icon, { d: "M11 4 6 9l5 5" }) },
    { label: "Forward", icon: h(Icon, { d: "m7 4 5 5-5 5" }), disabled: true },
  ],
  h(ToolbarTitle, { title: titles[page.value ?? "home"] ?? page.value }),
  "spacer",
  [
    {
      label: "Shuffle",
      icon: h(Icon, {
        d: "M2.5 5h2.500c3 0 4 8 7 8h3.500M13.500 11l2 2-2 2M2.5 13h2.500c1 0 1.800-.9 2.500-2M10.500 7c.5-1.100 1.100-2 2-2h3M13.500 3l2 2-2 2",
      }),
      pressed: shuffle.value,
      onSelect: () => {
        shuffle.value = !shuffle.value;
      },
    },
    { label: "Play", icon: h(Icon, { d: "M5.500 3.500v11l9-5.500z" }) },
  ],
  [{ label: "More", icon: ellipsis }],
]);
</script>

<template>
  <SidebarProvider :breakpoint="480" :shortcut="false">
    <Sidebar aria-label="Music" v-model="page">
      <SidebarHeader>
        <SidebarTrigger />
        <SearchField aria-label="Search" placeholder="Search" />
      </SidebarHeader>
      <!-- The header is 102px deep. -->
      <ScrollArea :bar="102">
        <SidebarContent>
          <SidebarGroup>
            <SidebarGroupContent>
              <SidebarMenu>
                <SidebarMenuItem>
                  <SidebarMenuButton value="home">
                    <Icon d="M3 8.500 9 3.500l6 5v6h-4v-4H7v4H3z" />
                    <span>Home</span>
                  </SidebarMenuButton>
                </SidebarMenuItem>
                <SidebarMenuItem>
                  <SidebarMenuButton value="radio">
                    <Icon
                      d="M9 10.500a1.500 1.500 0 1 0 0-3 1.500 1.500 0 0 0 0 3zM5.500 12.500a5 5 0 0 1 0-7M12.500 5.500a5 5 0 0 1 0 7M3.500 14.500a8 8 0 0 1 0-11M14.500 3.500a8 8 0 0 1 0 11"
                    />
                    <span>Radio</span>
                  </SidebarMenuButton>
                </SidebarMenuItem>
              </SidebarMenu>
            </SidebarGroupContent>
          </SidebarGroup>
          <SidebarGroup collapsible>
            <SidebarGroupLabel>Library</SidebarGroupLabel>
            <SidebarGroupContent>
              <SidebarMenu>
                <SidebarMenuItem v-for="item in library" :key="item.value">
                  <SidebarMenuButton :value="item.value">
                    <Icon :d="item.d" />
                    <span>{{ item.label }}</span>
                  </SidebarMenuButton>
                  <SidebarMenuBadge v-if="item.count">{{ item.count }}</SidebarMenuBadge>
                </SidebarMenuItem>
              </SidebarMenu>
            </SidebarGroupContent>
          </SidebarGroup>
          <SidebarGroup collapsible>
            <SidebarGroupLabel>Playlists</SidebarGroupLabel>
            <SidebarGroupAction aria-label="New Playlist">
              <Icon d="M9 4v10M4 9h10" />
            </SidebarGroupAction>
            <SidebarGroupContent>
              <SidebarMenu>
                <SidebarMenuItem>
                  <SidebarMenuButton value="all">
                    <Icon d="M3.500 3.500h4v4h-4zM10.500 3.500h4v4h-4zM3.500 10.500h4v4h-4zM10.500 10.500h4v4h-4z" />
                    <span>All Playlists</span>
                  </SidebarMenuButton>
                </SidebarMenuItem>
                <SidebarMenuItem collapsible :default-open="false">
                  <SidebarMenuButton>
                    <Icon
                      d="M2.500 5.500a1 1 0 0 1 1-1h3.500l1.500 1.500h6a1 1 0 0 1 1 1v6a1 1 0 0 1-1 1h-11a1 1 0 0 1-1-1z"
                    />
                    <span>Focus</span>
                  </SidebarMenuButton>
                  <SidebarMenuSub>
                    <SidebarMenuSubItem v-for="name in ['Deep Work', 'Late Night', 'Rainy Day']" :key="name">
                      <SidebarMenuSubButton :value="name">{{ name }}</SidebarMenuSubButton>
                    </SidebarMenuSubItem>
                  </SidebarMenuSub>
                </SidebarMenuItem>
              </SidebarMenu>
            </SidebarGroupContent>
          </SidebarGroup>
        </SidebarContent>
      </ScrollArea>
      <SidebarFooter>
        <SidebarMenu>
          <SidebarMenuItem>
            <SidebarMenuButton size="lg">
              <span
                style="
                  flex: none;
                  display: grid;
                  place-items: center;
                  width: 30px;
                  height: 30px;
                  border-radius: 15px;
                  background: #ff375f;
                  color: #fff;
                  font-weight: 600;
                "
              >
                K
              </span>
              <span>Kelvin</span>
            </SidebarMenuButton>
          </SidebarMenuItem>
        </SidebarMenu>
      </SidebarFooter>
    </Sidebar>
    <SidebarInset class="demo-window">
      <div class="demo">
        <Toolbar aria-label="Music" class="demo-bar" :items="toolbarItems" />
        <ScrollArea :bar="60">
          <div class="demo-scroll">
            <div class="demo-hero" style="background: linear-gradient(135deg, #ff375f, #bf5af2 55%, #5e5ce6)">
              <span>Made for You</span>
              <strong>Morning Mix</strong>
            </div>
            <h4>Recently Played</h4>
            <div class="demo-shelf">
              <figure v-for="album in albums" :key="album.title">
                <div :style="{ background: album.art }" />
                <figcaption>
                  {{ album.title }}
                  <span class="demo-muted">{{ album.artist }}</span>
                </figcaption>
              </figure>
            </div>
          </div>
        </ScrollArea>
      </div>
    </SidebarInset>
  </SidebarProvider>
</template>
