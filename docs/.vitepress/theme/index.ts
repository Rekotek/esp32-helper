import DefaultTheme from 'vitepress/theme'
import type { Theme } from 'vitepress'
import PinMap from './PinMap.vue'
import CalcBoost from './CalcBoost.vue'
import CalcRuntime from './CalcRuntime.vue'
import './custom.css'

export default {
  extends: DefaultTheme,
  enhanceApp({ app }) {
    app.component('PinMap', PinMap)
    app.component('CalcBoost', CalcBoost)
    app.component('CalcRuntime', CalcRuntime)
  },
} satisfies Theme
