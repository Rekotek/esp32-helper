<script setup>
import { ref, computed } from 'vue'
const uOut = ref(5), iOut = ref(1), uBat = ref(3.7), eff = ref(85)
const iBat = computed(() => (uOut.value * iOut.value) / (uBat.value * eff.value / 100))
const fmt = x => (isFinite(x) ? x.toFixed(2).replace('.', ',') : '—')
</script>
<template>
  <div class="calc">
    <div class="calc-row">
      <label>Напряжение выхода, В<input type="number" v-model.number="uOut" step="0.1" min="0" /></label>
      <label>Ток нагрузки, А<input type="number" v-model.number="iOut" step="0.05" min="0" /></label>
      <label>Напряжение аккумулятора, В<input type="number" v-model.number="uBat" step="0.1" min="2.5" /></label>
      <label>КПД DC-DC, %<input type="number" v-model.number="eff" step="1" min="10" max="100" /></label>
    </div>
    <p class="calc-out">Ток из аккумулятора: <b>≈ {{ fmt(iBat) }} А</b>.
      <span v-if="iBat > 2" class="bad">Больше 2 А: проверьте, выдержат ли защита аккумулятора и DC-DC.</span>
      <span v-else-if="iBat > 1" class="warn">Больше 1 А: проверьте даташит защиты аккумулятора и DC-DC.</span>
    </p>
    <p class="calc-note">Аккумулятор садится: при 3,3 В ток будет больше, чем при 4,2 В. Считайте по нижнему напряжению.</p>
  </div>
</template>
