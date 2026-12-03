<script setup lang="ts">
import { ref } from "vue";
import { Combobox } from "@liquidui/vue";

const cities = [
  "Amsterdam",
  "Berlin",
  "Copenhagen",
  "Dublin",
  "Helsinki",
  "Lisbon",
  "London",
  "Madrid",
  "Oslo",
  "Paris",
  "Prague",
  "Rome",
  "Stockholm",
  "Vienna",
  "Zurich",
];

const city = ref<string | null>("Lisbon");
</script>

<template>
  <Combobox
    aria-label="City"
    placeholder="Choose a city"
    :items="cities.map((name) => ({ value: name, disabled: name === 'Oslo' }))"
    v-model="city"
    style="max-width: 260px"
  />
</template>
