<script setup lang="ts">
import { ref } from "vue";
import { Button, Combobox, Input, Modal } from "@liquidui/vue";

const zones = [
  { value: "utc-8", label: "Pacific Time (UTC−8)" },
  { value: "utc-5", label: "Eastern Time (UTC−5)" },
  { value: "utc", label: "Greenwich Mean Time (UTC)" },
  { value: "utc+1", label: "Central European Time (UTC+1)" },
  { value: "utc+5.5", label: "India Standard Time (UTC+5:30)" },
  { value: "utc+8", label: "China Standard Time (UTC+8)" },
  { value: "utc+9", label: "Japan Standard Time (UTC+9)" },
  { value: "utc+10", label: "Australian Eastern Time (UTC+10)" },
];

const open = ref(false);
</script>

<template>
  <Button @click="open = true">New event…</Button>
  <Modal v-model="open" title="New event">
    <template #footer>
      <Button @click="open = false">Cancel</Button>
      <Button variant="filled" @click="open = false">Add</Button>
    </template>
    <div style="display: grid; gap: 12px">
      <Input aria-label="Title" placeholder="Title" style="max-width: none" />
      <Combobox
        aria-label="Time zone"
        placeholder="Time zone"
        :items="zones"
        default-value="utc"
        style="max-width: none"
      />
    </div>
  </Modal>
</template>
