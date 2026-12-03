<script setup lang="ts">
import { h, type FunctionalComponent, type CSSProperties, ref } from "vue";
import { Button, Input, Modal, SearchField, Select } from "@liquidui/vue";

const places = ["Recents", "Applications", "Desktop", "Documents", "Downloads", "iCloud Drive"];

const files = ["Archive", "Invoices", "Notes.txt", "Photos", "Plan.pages", "Report.pdf", "Taxes 2025", "Untitled.key"];

const field: CSSProperties = {
  display: "grid",
  gridTemplateColumns: "72px 1fr",
  alignItems: "center",
  gap: "10px",
  fontSize: "13px",
};

const Row: FunctionalComponent<{ on?: boolean; dim?: boolean; stripe?: boolean; onClick?: () => void }> = (
  { on, dim, stripe, onClick },
  { slots },
) => {
  return h(
    "div",
    {
      onClick,
      style: {
        padding: "5px 8px",
        borderRadius: "6px",
        opacity: dim ? 0.4 : 1,
        color: on ? "#fff" : "inherit",
        background: on
          ? "var(--lg-accent, #0a84ff)"
          : stripe
            ? "color-mix(in srgb, currentColor 4%, transparent)"
            : "transparent",
      },
    },
    slots.default?.(),
  );
};

function Chevron({ up }: { up?: boolean }) {
  return h(
    "svg",
    {
      viewBox: "0 0 16 16",
      width: "16",
      height: "16",
      fill: "none",
      stroke: "currentColor",
      "stroke-width": "1.75",
      "stroke-linecap": "round",
      "stroke-linejoin": "round",
      "aria-hidden": "true",
    },
    [h("path", { d: up ? "M4 10l4-4 4 4" : "M4 6l4 4 4-4" })],
  );
}

const open = ref(false);
const full = ref(false);
const place = ref("Documents");
</script>

<template>
  <Button @click="open = true">Save…</Button>
  <Modal
    size="sm"
    v-model="open"
    aria-label="Save"
    :close-button="false"
    :style="{ '--lg-modal-width': full ? '720px' : '440px' }"
  >
    <template #footer>
      <Button v-if="full" style="margin-inline-end: auto">New Folder</Button>
      <Button @click="open = false">Cancel</Button>
      <Button variant="filled" type="submit" form="save-as">Save</Button>
    </template>
    <form
      id="save-as"
      @submit.prevent="open = false"
      style="display: grid; gap: 10px; max-width: 400px; margin: 4px auto 0"
    >
      <label :style="field">
        <span style="text-align: end">Save As:</span>
        <Input aria-label="Save As" default-value="Untitled" autofocus />
      </label>
      <label :style="field">
        <span style="text-align: end">Tags:</span>
        <Input aria-label="Tags" />
      </label>
      <div v-if="!full" :style="field">
        <span style="text-align: end">Where:</span>
        <div style="display: flex; gap: 8px">
          <Select
            aria-label="Where"
            v-model="place"
            :items="places.map((value) => ({ value, label: value }))"
            style="flex: 1"
          />
          <Button aria-label="Show the browser" :aria-expanded="false" @click="full = true">
            <template #icon><Chevron /></template>
          </Button>
        </div>
      </div>
    </form>
    <div v-if="full" style="display: flex; gap: 16px; height: 300px; margin-top: 16px; font-size: 13px">
      <nav aria-label="Places" style="flex: none; width: 150px; overflow: auto">
        <div style="padding: 4px 8px; font-size: 11px; font-weight: 600; opacity: 0.5">Favourites</div>
        <template v-for="name in places" :key="name">
          <Row :on="name === place" @click="place = name">{{ name }}</Row>
        </template>
      </nav>
      <div style="flex: 1; min-width: 0; display: flex; flex-direction: column; gap: 8px">
        <div style="display: flex; gap: 8px">
          <Button aria-label="Hide the browser" aria-expanded="true" @click="full = false">
            <template #icon><Chevron :up="true" /></template>
          </Button>
          <Select
            aria-label="Where"
            v-model="place"
            :items="places.map((value) => ({ value, label: value }))"
            style="flex: 1"
          />
          <SearchField aria-label="Search" placeholder="Search" style="width: 180px" />
        </div>
        <div
          role="listbox"
          :aria-label="place"
          style="
            flex: 1;
            overflow: auto;
            border-radius: 10px;
            background: color-mix(in srgb, currentColor 5%, transparent);
            padding: 4px;
          "
        >
          <template v-for="(name, index) in files" :key="name">
            <Row :dim="name.includes('.')" :stripe="index % 2 === 1">{{ name }}</Row>
          </template>
        </div>
      </div>
    </div>
  </Modal>
</template>
