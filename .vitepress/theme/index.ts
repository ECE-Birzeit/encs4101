// https://vitepress.dev/guide/custom-theme
import { h } from 'vue'
import type { Theme } from 'vitepress'
import DefaultTheme from 'vitepress/theme'
import './custom.css'

import RegisterSW from './components/RegisterSW.vue'
import JumpToProcedure from './components/JumpToProcedure.vue'
import ContinueReading from './components/ContinueReading.vue'
import PinoutPanel from './components/PinoutPanel.vue'

export default {
  extends: DefaultTheme,
  Layout() {
    return h(DefaultTheme.Layout, null, {
      'home-hero-actions-after': () => h(ContinueReading, { lab: 'encs4101', mode: 'card' }),
      'doc-before': () => h(JumpToProcedure),
      'layout-bottom': () => [
        h(RegisterSW),
        h(ContinueReading, { lab: 'encs4101', mode: 'track' }),
        h(PinoutPanel, { boards: [{ key: 'f407-discovery', label: 'F407 Discovery' }, { key: 'f411-nucleo', label: 'F411 Nucleo' }], width: 2000 }),
      ],
    })
  },
} satisfies Theme
