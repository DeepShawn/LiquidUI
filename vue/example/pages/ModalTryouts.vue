<script setup lang="ts">
import Example from "./Example.vue";
import Page from "./Page.vue";
</script>

<template>
  <Page title="Modal try-outs" lead="macOS's more involved modals, rebuilt with Modal as it is.">
    <h2>Wi-Fi details</h2>
    <Example name="modal-network" :height="200" />
    <h2>Save panel</h2>
    <Example name="modal-save" :height="200" />
    <h2>Print</h2>
    <Example name="modal-print" :height="200" />
    <h2>Add account</h2>
    <Example name="modal-assistant" :height="200" />
  </Page>
</template>
