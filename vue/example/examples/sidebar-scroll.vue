<script setup lang="ts">
import { h, ref, computed } from "vue";
import {
  ScrollArea,
  SearchField,
  Sidebar,
  SidebarContent,
  SidebarGroup,
  SidebarGroupContent,
  SidebarGroupLabel,
  SidebarHeader,
  SidebarInset,
  SidebarMenu,
  SidebarMenuBadge,
  SidebarMenuButton,
  SidebarMenuItem,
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
const folder = "M2.500 5.500a1 1 0 0 1 1-1h3.500l1.500 1.500h6a1 1 0 0 1 1 1v6a1 1 0 0 1-1 1h-11a1 1 0 0 1-1-1z";

const groups = [
  { title: "iCloud", folders: ["All iCloud", "Notes", "Recipes", "Travel", "Reading", "Work", "Garden", "House"] },
  { title: "On My Mac", folders: ["Drafts", "Receipts", "Sketches", "Meeting Notes", "Lists", "Journal", "Archive"] },
  { title: "Shared", folders: ["Family", "Book Club", "Allotment", "Road Trip"] },
];

const open = ref<string | null>("Notes");
const sought = ref("");
const shown = computed(() =>
  groups
    .map((group) => ({
      ...group,
      folders: group.folders.filter((name) => name.toLowerCase().includes(sought.value.trim().toLowerCase())),
    }))
    .filter((group) => group.folders.length),
);
const toolbarItems = computed(() => [
  h(ToolbarTitle, { title: open.value, subtitle: "iCloud" }),
  "spacer",
  [{ label: "New Note", icon: h(Icon, { d: "M9 3.500v11M3.500 9h11" }) }],
]);
</script>

<template>
  <SidebarProvider :breakpoint="480" :shortcut="false">
    <Sidebar aria-label="Folders" v-model="open">
      <SidebarHeader>
        <SidebarTrigger />
        <SearchField aria-label="Find a folder" placeholder="Search" v-model="sought" />
      </SidebarHeader>
      <!-- The header is 102px deep. -->
      <ScrollArea :bar="102">
        <SidebarContent>
          <SidebarGroup v-for="group in shown" :key="group.title">
            <SidebarGroupLabel>{{ group.title }}</SidebarGroupLabel>
            <SidebarGroupContent>
              <SidebarMenu>
                <SidebarMenuItem v-for="(name, index) in group.folders" :key="name">
                  <SidebarMenuButton :value="name">
                    <Icon :d="folder" />
                    <span>{{ name }}</span>
                  </SidebarMenuButton>
                  <SidebarMenuBadge>{{ 3 + ((index * 7 + name.length) % 24) }}</SidebarMenuBadge>
                </SidebarMenuItem>
              </SidebarMenu>
            </SidebarGroupContent>
          </SidebarGroup>
        </SidebarContent>
      </ScrollArea>
    </Sidebar>
    <SidebarInset class="demo-window">
      <div class="demo">
        <Toolbar aria-label="Folder" class="demo-bar" :items="toolbarItems" />
        <ScrollArea :bar="60">
          <div class="demo-scroll">
            <p class="demo-muted">
              Scroll the folders: they pass up behind the search field and go out of focus there.
            </p>
          </div>
        </ScrollArea>
      </div>
    </SidebarInset>
  </SidebarProvider>
</template>
