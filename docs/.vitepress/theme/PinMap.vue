<script setup>
import { ref, computed, onMounted, watch } from 'vue'
import { BOARDS, GPIOS, pinInfo, STATUS_LABEL } from './boards.js'

const board = ref('supermini')
const sel = ref(48)
const q = ref('')
const show = ref({ free: true, caution: true, busy: true, na: false })

onMounted(() => {
  const p = new URLSearchParams(location.search)
  if (p.get('board') in BOARDS) board.value = p.get('board')
  if (p.has('gpio')) sel.value = +p.get('gpio')
})
watch([board, sel], () => {
  if (typeof history !== 'undefined')
    history.replaceState(null, '', `?board=${board.value}&gpio=${sel.value}`)
})

function matches(g, info) {
  if (!show.value[info.status]) return false
  const s = q.value.trim().toLowerCase()
  if (!s) return true
  if (/^\d+$/.test(s)) return String(g) === s
  return (info.funcs.join(' ') + ' ' + info.note).toLowerCase().includes(s)
}
const pins = computed(() => GPIOS.map(g => ({ g, ...pinInfo(board.value, g) })).filter(p => matches(p.g, p)))
const cur = computed(() => pinInfo(board.value, sel.value))
const all = computed(() => GPIOS.map(g => ({ g, ...pinInfo(board.value, g) })))
const cmp = computed(() => Object.keys(BOARDS).map(k => ({ k, name: BOARDS[k].short, ...pinInfo(k, sel.value) })))
</script>

<template>
  <div class="pinmap">
    <div class="pm-toolbar">
      <div class="pm-seg">
        <button v-for="(b, k) in BOARDS" :key="k" :class="{ on: k === board }" @click="board = k">{{ b.short }}</button>
      </div>
    </div>
    <div class="pm-toolbar">
      <input type="search" v-model="q" placeholder="Номер или функция: 48, ADC1, TOUCH…" />
      <div class="pm-chips">
        <label v-for="(label, st) in STATUS_LABEL" :key="st"><input type="checkbox" v-model="show[st]" /> {{ label }}</label>
      </div>
    </div>
    <div class="pm-grid">
      <button v-for="p in pins" :key="p.g" :class="[p.status, { sel: p.g === sel }]" :title="p.funcs.join(', ')" @click="sel = p.g">{{ p.g }}</button>
    </div>
    <p v-if="!pins.length" style="color:var(--vp-c-text-2)">Нет выводов под фильтр.</p>
    <div class="pm-detail">
      <h4>GPIO{{ sel }} <span :class="'st st-' + cur.status">{{ STATUS_LABEL[cur.status] }}</span></h4>
      <div style="color:var(--vp-c-text-2);font-size:13px;margin-bottom:6px">{{ BOARDS[board].name }}</div>
      <p style="margin:4px 0">{{ cur.note }}</p>
      <p style="margin:4px 0"><b>Функции:</b>
        <template v-if="cur.funcs.length"><code v-for="f in cur.funcs" :key="f" style="margin-right:4px">{{ f }}</code></template>
        <template v-else>цифровой ввод/вывод</template>
      </p>
    </div>
    <h3>Этот вывод на других платах</h3>
    <table>
      <tr><th>Плата</th><th>GPIO{{ sel }}</th><th>Комментарий</th></tr>
      <tr v-for="c in cmp" :key="c.k"><td>{{ c.name }}</td><td><span :class="'st st-' + c.status">{{ STATUS_LABEL[c.status] }}</span></td><td>{{ c.note }}</td></tr>
    </table>
    <h3>Все выводы платы</h3>
    <table>
      <tr><th>GPIO</th><th>Статус</th><th>Функции</th><th>Комментарий</th></tr>
      <tr v-for="p in all" :key="p.g"><td><b>{{ p.g }}</b></td><td><span :class="'st st-' + p.status">{{ STATUS_LABEL[p.status] }}</span></td><td><code v-for="f in p.funcs" :key="f" style="margin-right:4px">{{ f }}</code></td><td>{{ p.note }}</td></tr>
    </table>
  </div>
</template>
