<script setup lang="ts">
import { type CSSProperties, ref } from "vue";
import { Button, Checkbox, Dialog, Input, Modal, Select, Switch } from "@liquidui/vue";

const panes = ["TCP/IP", "DNS", "WINS", "802.1X", "Proxies", "Hardware"];

const row: CSSProperties = {
  display: "flex",
  alignItems: "center",
  justifyContent: "space-between",
  gap: "16px",
  minHeight: "44px",
  padding: "0 12px",
};

const group: CSSProperties = {
  borderRadius: "12px",
  background: "color-mix(in srgb, currentColor 5%, transparent)",
  marginBottom: "16px",
};

const rule: CSSProperties = {
  height: "1px",
  margin: "0 12px",
  background: "color-mix(in srgb, currentColor 10%, transparent)",
};

const open = ref(false);
const pane = ref("TCP/IP");
const forget = ref(false);
function forgetNetwork() {
  forget.value = false;
  open.value = false;
}
</script>

<template>
  <Button @click="open = true">Details…</Button>
  <Modal size="sm" v-model="open" aria-label="Wi-Fi details" :close-button="false" style="--lg-modal-width: 680px">
    <template #footer>
      <Button style="margin-inline-end: auto" @click="forget = true">Forget This Network…</Button>
      <Button @click="open = false">Cancel</Button>
      <Button variant="filled" @click="open = false">OK</Button>
    </template>
    <div style="display: flex; gap: 20px; height: 380px">
      <nav aria-label="Panes" style="flex: none; width: 150px; display: flex; flex-direction: column; gap: 2px">
        <button
          v-for="name in panes"
          :key="name"
          type="button"
          :aria-current="name === pane"
          @click="pane = name"
          :style="{
            all: 'unset',
            boxSizing: 'border-box',
            padding: '6px 10px',
            borderRadius: '8px',
            font: 'inherit',
            fontSize: '13px',
            cursor: 'default',
            color: name === pane ? '#fff' : 'inherit',
            background: name === pane ? 'var(--lg-accent, #0a84ff)' : 'transparent',
          }"
        >
          {{ name }}
        </button>
      </nav>
      <div style="flex: 1; min-width: 0; overflow: auto; font-size: 13px">
        <div role="heading" :aria-level="2" style="margin: 4px 0 12px; font-size: 15px; font-weight: 600">
          {{ pane }}
        </div>
        <div :style="group">
          <label :style="row">
            Configure IPv4
            <Select
              aria-label="Configure IPv4"
              default-value="dhcp"
              :items="[
                { value: 'dhcp', label: 'Using DHCP' },
                { value: 'manual', label: 'Manually' },
              ]"
            />
          </label>
          <div :style="rule" />
          <label :style="row">
            IP address
            <Input aria-label="IP address" default-value="192.168.1.24" style="width: 180px" />
          </label>
          <div :style="rule" />
          <label :style="row">
            Router
            <Input aria-label="Router" default-value="192.168.1.1" style="width: 180px" />
          </label>
        </div>
        <div :style="group">
          <label :style="row">
            Limit IP address tracking
            <Switch aria-label="Limit IP address tracking" default-checked />
          </label>
          <div :style="rule" />
          <label :style="row">
            Low data mode
            <Switch aria-label="Low data mode" />
          </label>
          <div :style="rule" />
          <label :style="{ ...row, justifyContent: 'flex-start', gap: '8px' }">
            <Checkbox default-checked />
            Automatically join this network
          </label>
        </div>
      </div>
    </div>
  </Modal>
  <Dialog
    v-model="forget"
    title="Forget “Studio”?"
    description="Your Mac and other devices using iCloud Keychain will no longer join this network."
  >
    <template #actions>
      <Button @click="forget = false">Cancel</Button>
      <Button destructive @click="forgetNetwork">Forget</Button>
    </template>
  </Dialog>
</template>
