<script setup>
import { ref, computed } from 'vue'
const cap = ref(2000), use = ref(80), iWork = ref(100), tWork = ref(5), iSleep = ref(0.05), tSleep = ref(600)
const avg = computed(() => (iWork.value * tWork.value + iSleep.value * tSleep.value) / (tWork.value + tSleep.value))
const hours = computed(() => (cap.value * use.value / 100) / avg.value)
const fmt = (x, d = 1) => (isFinite(x) ? x.toFixed(d).replace('.', ',') : '—')
</script>
<template>
  <div class="calc">
    <div class="calc-row">
      <label>Ёмкость, мА·ч<input type="number" v-model.number="cap" min="1" /></label>
      <label>Используемая доля, %<input type="number" v-model.number="use" min="1" max="100" /></label>
      <label>Ток в работе, мА<input type="number" v-model.number="iWork" step="1" min="0" /></label>
      <label>Время работы, с<input type="number" v-model.number="tWork" step="1" min="0" /></label>
      <label>Ток во сне, мА<input type="number" v-model.number="iSleep" step="0.01" min="0" /></label>
      <label>Время сна, с<input type="number" v-model.number="tSleep" step="1" min="0" /></label>
    </div>
    <p class="calc-out">Средний ток: <b>{{ fmt(avg, 2) }} мА</b>. Время работы: <b>≈ {{ fmt(hours) }} ч</b> (≈ {{ fmt(hours / 24) }} сут).</p>
  </div>
</template>
