<script setup lang="ts">
import { ref, computed, watch } from "vue";
import { Button, Input, Modal, Progress, RadioGroup, SegmentedControl, Switch } from "@liquidui/vue";

const steps = ["Account", "Sign in", "Apps", "Setting up"];

const apps = ["Mail", "Contacts", "Calendars", "Reminders", "Notes"];

const open = ref(false);
const step = ref(0);
const kind = ref("personal");
const done = ref(0);
const busy = computed(() => step.value === 3 && done.value < 1);

watch(step, (current, _, cleanUp) => {
  if (current !== 3) {
    done.value = 0;
    return;
  }
  const timer = setInterval(() => {
    done.value = Math.min(1, done.value + 0.04);
  }, 100);
  cleanUp(() => clearInterval(timer));
});
const close = (next: boolean) => {
  open.value = next;
  if (next) step.value = 0;
};
</script>

<template>
  <Button @click="close(true)">Add Account…</Button>
  <Modal
    size="sm"
    :open="open"
    @open-change="close"
    aria-label="Add account"
    :dismissible="!busy"
    :close-button="!busy"
    :style="{ '--lg-modal-width': step === 2 ? '520px' : '420px' }"
  >
    <template #title>
      <template v-if="step < 3">
        <SegmentedControl
          aria-label="Kind of account"
          v-model="kind"
          :items="[
            { value: 'personal', label: 'Personal' },
            { value: 'work', label: 'Work' },
          ]"
        />
      </template>
      <template v-else>Setting up</template>
    </template>
    <template #footer>
      <span style="margin-inline-end: auto; align-self: center; font-size: 12px; opacity: 0.6">
        Step {{ step + 1 }} of {{ steps.length }}
      </span>
      <Button v-if="step > 0 &amp;&amp; step < 3" @click="step--">Back</Button>
      <Button v-if="step < 3" variant="filled" @click="step++">Continue</Button>
      <Button v-else variant="filled" :disabled="busy" @click="close(false)">Done</Button>
    </template>
    <RadioGroup
      v-if="step === 0"
      aria-label="Provider"
      default-value="icloud"
      :items="
        ['iCloud', 'Microsoft Exchange', 'Google', 'Yahoo', 'Other…'].map((label) => ({
          value: label.toLowerCase(),
          label,
        }))
      "
    />
    <div v-if="step === 1" style="display: grid; gap: 10px">
      <Input aria-label="Email" type="email" placeholder="Email" autofocus />
      <Input aria-label="Password" type="password" placeholder="Password" />
    </div>
    <div v-if="step === 2" style="display: grid; grid-template-columns: 1fr 1fr; gap: 4px 24px">
      <label
        v-for="name in apps"
        :key="name"
        style="display: flex; align-items: center; justify-content: space-between; min-height: 44px"
      >
        {{ name }}
        <Switch :aria-label="name" default-checked />
      </label>
    </div>
    <div v-if="step === 3" style="display: grid; gap: 12px; justify-items: center; padding: 12px 0">
      <Progress aria-label="Setting up" :value="done" style="width: 100%" />
      <span style="font-size: 13px; opacity: 0.6">{{ busy ? "Fetching your mail…" : "Your account is ready." }}</span>
    </div>
  </Modal>
</template>
