<script setup lang="ts">
import { h, type CSSProperties, ref, computed } from "vue";
import {
  Button,
  Checkbox,
  Dialog,
  Glass,
  Progress,
  RadioGroup,
  SearchField,
  SegmentedControl,
  Select,
  Sheet,
  Sidebar,
  SidebarContent,
  SidebarGroup,
  SidebarGroupContent,
  SidebarGroupLabel,
  SidebarMenu,
  SidebarMenuButton,
  SidebarMenuItem,
  Slider,
  Stepper,
  Switch,
  Toolbar,
} from "@liquidui/vue";

const icon = (d: string) =>
  h(
    "svg",
    {
      width: "18",
      height: "18",
      viewBox: "0 0 18 18",
      fill: "none",
      stroke: "currentColor",
      "stroke-width": "1.6",
      "stroke-linecap": "round",
      "stroke-linejoin": "round",
      "aria-hidden": "true",
    },
    [h("path", { d })],
  );
const groups = [
  {
    title: "Library",
    items: [
      { value: "controls", label: "Controls", icon: icon("M3 6h6M13 6h2M3 12h2M9 12h6M11 4v4M7 10v4") },
      { value: "sheet", label: "Sheet", icon: icon("M3 4.5h12v9H3zM3 10.5h12") },
      { value: "dialog", label: "Dialog", icon: icon("M3 4h12v8H8l-3 2.5V12H3zM9 6.5v2.5M9 10.2v.1") },
    ],
  },
  {
    title: "Favourites",
    items: [
      { value: "recents", label: "Recents", icon: icon("M9 3a6 6 0 1 0 0 12A6 6 0 0 0 9 3zM9 6v3l2 1.5") },
      { value: "trash", label: "Trash", icon: icon("M4 5.5h10M7 5.5V4h4v1.5M5.5 5.5l.5 9h6l.5-9") },
    ],
  },
];

const row: CSSProperties = { display: "flex", alignItems: "center", gap: "12px", flexWrap: "wrap" };

const page = ref<string | null>("controls");
const view = ref("grid");
const count = ref(3);
const sheet = ref(false);
const alert = ref(false);
const toolbarItems = computed(() => [
  [
    { label: "Back", icon: icon("M11 4 6 9l5 5") },
    { label: "Forward", icon: icon("m7 4 5 5-5 5"), disabled: true },
  ],
  "spacer",
  [
    {
      label: "Grid",
      icon: icon("M3.5 3.5h4v4h-4zM10.5 3.5h4v4h-4zM3.5 10.5h4v4h-4zM10.5 10.5h4v4h-4z"),
      pressed: view.value === "grid",
      onSelect: () => {
        view.value = "grid";
      },
    },
    {
      label: "List",
      icon: icon("M6.5 5h8M6.5 9h8M6.5 13h8M3.5 5h.01M3.5 9h.01M3.5 13h.01"),
      pressed: view.value === "list",
      onSelect: () => {
        view.value = "list";
      },
    },
  ],
  [
    {
      label: "Add",
      icon: icon("M9 3.5v11M3.5 9h11"),
      onSelect: () => {
        sheet.value = true;
      },
    },
  ],
  h(SearchField, { "aria-label": "Search", placeholder: "Search", style: { width: "130px" } }),
]);
</script>

<template>
  <div style="display: flex; gap: 12px; width: min(100%, 680px); height: 480px; text-align: start">
    <Sidebar aria-label="Library" style="width: 180px" v-model="page">
      <SidebarContent>
        <SidebarGroup v-for="group in groups" :key="group.title">
          <SidebarGroupLabel>{{ group.title }}</SidebarGroupLabel>
          <SidebarGroupContent>
            <SidebarMenu>
              <SidebarMenuItem v-for="item in group.items" :key="item.value">
                <SidebarMenuButton :value="item.value">
                  <component :is="item.icon" />
                  <span>{{ item.label }}</span>
                </SidebarMenuButton>
              </SidebarMenuItem>
            </SidebarMenu>
          </SidebarGroupContent>
        </SidebarGroup>
      </SidebarContent>
    </Sidebar>
    <div style="flex: 1; min-width: 0; display: flex; flex-direction: column; gap: 16px">
      <Toolbar aria-label="Controls" :items="toolbarItems" />
      <Glass style="border-radius: 24px; padding: 20px; display: grid; gap: 16px; font-size: 14px">
        <div :style="row">
          <label :style="row">
            Switch
            <Switch default-checked />
          </label>
          <label :style="{ ...row, gap: '8px' }">
            <Checkbox default-checked />
            Checkbox
          </label>
          <span :style="{ ...row, gap: '8px' }">
            Count {{ count }}
            <Stepper aria-label="Count" v-model="count" :min="0" :max="9" />
          </span>
        </div>
        <RadioGroup
          aria-label="Radio"
          orientation="horizontal"
          default-value="two"
          :items="[
            { value: 'one', label: 'One' },
            { value: 'two', label: 'Two' },
            { value: 'three', label: 'Three' },
          ]"
        />
        <div :style="row">
          <Select
            aria-label="Pop-up"
            :items="[
              { value: 'auto', label: 'Automatic' },
              { value: 'light', label: 'Light' },
              { value: 'dark', label: 'Dark' },
            ]"
          />
          <SegmentedControl
            aria-label="Range"
            default-value="day"
            :items="[
              { value: 'day', label: 'Day' },
              { value: 'week', label: 'Week' },
              { value: 'month', label: 'Month' },
            ]"
          />
        </div>
        <Slider aria-label="Volume" :default-value="40" />
        <Progress aria-label="Progress" :value="0.4" style="max-width: none" />
        <div :style="row">
          <Button @click="sheet = true">Show Sheet</Button>
          <Button @click="alert = true">Show Alert</Button>
          <Button variant="filled">Prominent</Button>
        </div>
      </Glass>
    </div>
    <Sheet aria-label="New folder" v-model="sheet">
      <h3 style="margin: 0 0 4px">New Folder</h3>
      <p style="margin: 0 0 16px; opacity: 0.7">Drag it down, or press Escape, to close it.</p>
      <div :style="{ ...row, justifyContent: 'flex-end' }">
        <Button @click="sheet = false">Cancel</Button>
        <Button variant="filled" @click="sheet = false">Create</Button>
      </div>
    </Sheet>
    <Dialog
      v-model="alert"
      title="Delete “Notes”?"
      description="This item will be deleted immediately. You can’t undo this action."
    >
      <template #actions>
        <Button @click="alert = false">Cancel</Button>
        <Button destructive @click="alert = false">Delete</Button>
      </template>
    </Dialog>
  </div>
</template>
