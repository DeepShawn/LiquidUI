<script setup lang="ts">
import { ref } from "vue";
import { Button, Input, Modal, Switch } from "@liquidui/vue";

const open = ref(false);
</script>

<template>
  <Button @click="open = true">New project…</Button>
  <Modal v-model="open" title="New project">
    <template #footer>
      <Button @click="open = false">Cancel</Button>
      <Button variant="filled" @click="open = false">Create</Button>
    </template>
    <div style="display: grid; gap: 12px">
      <Input aria-label="Name" placeholder="Name" style="max-width: none" />
      <Input aria-label="Description" placeholder="Description" style="max-width: none" />
      <label style="display: flex; align-items: center; justify-content: space-between; gap: 12px">
        Share with my team
        <Switch default-checked />
      </label>
    </div>
  </Modal>
</template>
