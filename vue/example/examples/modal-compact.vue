<script setup lang="ts">
import { type CSSProperties, ref } from "vue";
import { Button, Checkbox, Menu, Modal, RadioGroup, Select, Stepper } from "@liquidui/vue";

const row: CSSProperties = {
  display: "flex",
  alignItems: "center",
  justifyContent: "space-between",
  gap: "12px",
  minHeight: "36px",
};

const open = ref(false);
const copies = ref(1);
const pages = ref("all");
</script>

<template>
  <Button @click="open = true">Print…</Button>
  <Modal size="sm" v-model="open">
    <Modal.Header>
      <Modal.Title>Print</Modal.Title>
    </Modal.Header>
    <Modal.Body style="font-size: 13px">
      <label :style="row">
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
      <div :style="row">
        Copies
        <span style="display: flex; align-items: center; gap: 10px">
          {{ copies }}
          <Stepper aria-label="Copies" v-model="copies" :min="1" :max="99" />
        </span>
      </div>
      <div :style="{ ...row, alignItems: 'flex-start', paddingBlock: '8px' }">
        Pages
        <RadioGroup
          aria-label="Pages"
          v-model="pages"
          :items="[
            { value: 'all', label: 'All 12 pages' },
            { value: 'current', label: 'This page' },
          ]"
        />
      </div>
      <label :style="{ ...row, justifyContent: 'flex-start' }">
        <Checkbox default-checked />
        Print in colour
      </label>
    </Modal.Body>
    <Modal.Footer>
      <Menu
        aria-label="PDF"
        align="start"
        style="margin-inline-end: auto"
        :items="[{ label: 'Open in Preview' }, { label: 'Save as PDF…' }, 'separator', { label: 'Send in Mail' }]"
      />
      <Modal.Close>Cancel</Modal.Close>
      <Modal.Close variant="filled">Print</Modal.Close>
    </Modal.Footer>
  </Modal>
</template>
