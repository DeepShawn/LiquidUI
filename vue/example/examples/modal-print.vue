<script setup lang="ts">
import { type CSSProperties, ref } from "vue";
import { Button, Checkbox, Input, Menu, Modal, RadioGroup, Select, Stepper } from "@liquidui/vue";

const line: CSSProperties = {
  display: "flex",
  alignItems: "center",
  justifyContent: "space-between",
  gap: "12px",
  minHeight: "40px",
};

const rule: CSSProperties = {
  height: "1px",
  background: "color-mix(in srgb, currentColor 10%, transparent)",
  margin: "6px 0",
};

const open = ref(false);
const copies = ref(1);
const page = ref(1);
const pages = ref("all");
const layout = ref(false);
</script>

<template>
  <Button @click="open = true">Print…</Button>
  <Modal size="sm" v-model="open" title="Print" :close-button="false" style="--lg-modal-width: 700px">
    <template #footer>
      <div style="margin-inline-end: auto; display: flex; align-items: center; gap: 8px; font-size: 13px">
        <Menu
          aria-label="PDF"
          align="start"
          :items="[{ label: 'Open in Preview' }, { label: 'Save as PDF…' }, 'separator', { label: 'Send in Mail' }]"
        />
        PDF
      </div>
      <Button @click="open = false">Cancel</Button>
      <Button variant="filled" @click="open = false">Print</Button>
    </template>
    <div style="display: flex; gap: 24px; font-size: 13px">
      <div
        style="
          flex: none;
          width: 250px;
          position: sticky;
          top: 0;
          align-self: flex-start;
          display: grid;
          justify-items: center;
          gap: 10px;
        "
      >
        <div
          style="
            width: 200px;
            aspect-ratio: 210 / 297;
            border-radius: 4px;
            background: #fff;
            color: #111;
            padding: 18px;
            box-shadow: 0 4px 16px rgb(0 0 0 / 0.25);
            font-size: 7px;
            line-height: 1.5;
          "
        >
          <strong style="font-size: 11px">Quarterly report</strong>
          <p>
            Page {{ page }} of 12. Glass that bends what's behind it, a lens that lifts as it's held, and springs that
            take up where a drag lets go.
          </p>
        </div>
        <div style="display: flex; align-items: center; gap: 10px">
          <Stepper aria-label="Page" v-model="page" :min="1" :max="12" />
          {{ page }} of 12
        </div>
      </div>
      <div style="flex: 1; min-width: 0">
        <label :style="line">
          Printer
          <Select
            aria-label="Printer"
            default-value="studio"
            :items="[
              { value: 'studio', label: 'Studio LaserJet' },
              { value: 'office', label: 'Office Colour' },
            ]"
          />
        </label>
        <label :style="line">
          Presets
          <Select
            aria-label="Presets"
            default-value="default"
            :items="[
              { value: 'default', label: 'Default Settings' },
              { value: 'draft', label: 'Draft' },
            ]"
          />
        </label>
        <div :style="rule" />
        <div :style="line">
          Copies
          <span style="display: flex; align-items: center; gap: 10px">
            {{ copies }}
            <Stepper aria-label="Copies" v-model="copies" :min="1" :max="99" />
          </span>
        </div>
        <div :style="{ ...line, alignItems: 'flex-start', paddingTop: '10px' }">
          Pages
          <div style="display: grid; gap: 8px; justify-items: end">
            <RadioGroup
              aria-label="Pages"
              v-model="pages"
              :items="[
                { value: 'all', label: 'All 12 pages' },
                { value: 'range', label: 'Range' },
              ]"
            />
            <span :style="{ display: 'flex', alignItems: 'center', gap: '8px', opacity: pages === 'range' ? 1 : 0.4 }">
              from
              <Input aria-label="From" default-value="1" :disabled="pages !== 'range'" style="width: 64px" />
              to
              <Input aria-label="To" default-value="12" :disabled="pages !== 'range'" style="width: 64px" />
            </span>
          </div>
        </div>
        <label :style="{ ...line, justifyContent: 'flex-start' }">
          <Checkbox default-checked />
          Print in colour
        </label>
        <label :style="{ ...line, justifyContent: 'flex-start' }">
          <Checkbox />
          Double-sided
        </label>
        <div :style="rule" />
        <button
          type="button"
          :aria-expanded="layout"
          @click="layout = !layout"
          :style="{ all: 'unset', ...line, width: '100%', fontWeight: 600, cursor: 'default' }"
        >
          Layout
          <span aria-hidden="true" :style="{ rotate: layout ? '90deg' : '0deg', transition: 'rotate 0.2s' }">›</span>
        </button>
        <template v-if="layout">
          <label :style="line">
            Pages per sheet
            <Select
              aria-label="Pages per sheet"
              default-value="1"
              :items="['1', '2', '4', '6', '9', '16'].map((value) => ({ value, label: value }))"
            />
          </label>
          <label :style="line">
            Border
            <Select
              aria-label="Border"
              default-value="none"
              :items="[
                { value: 'none', label: 'None' },
                { value: 'hair', label: 'Single hairline' },
              ]"
            />
          </label>
          <label :style="{ ...line, justifyContent: 'flex-start' }">
            <Checkbox />
            Flip horizontally
          </label>
        </template>
        <div :style="rule" />
        <div :style="{ ...line, fontWeight: 600 }">
          Paper Handling
          <span aria-hidden="true">›</span>
        </div>
        <div :style="rule" />
        <div :style="{ ...line, fontWeight: 600 }">
          Printer Info
          <span aria-hidden="true">›</span>
        </div>
      </div>
    </div>
  </Modal>
</template>
