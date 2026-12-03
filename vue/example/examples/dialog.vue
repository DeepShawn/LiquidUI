<script setup lang="ts">
import { ref } from "vue";
import { Button, Dialog } from "@liquidui/vue";

const open = ref(false);
</script>

<template>
  <Button destructive @click="open = true">Delete…</Button>
  <Dialog
    v-model="open"
    title="Delete “Notes”?"
    description="This item will be deleted immediately. You can’t undo this action."
  >
    <template #actions>
      <Button @click="open = false">Cancel</Button>
      <Button destructive @click="open = false">Delete</Button>
    </template>
  </Dialog>
</template>
