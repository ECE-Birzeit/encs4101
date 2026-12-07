// https://vitepress.dev/guide/custom-theme
import { h } from 'vue'
import type { Theme } from 'vitepress'
import DefaultTheme from 'vitepress/theme'
import './custom.css'

import RegisterSW from './components/RegisterSW.vue'
import JumpToProcedure from './components/JumpToProcedure.vue'
import ContinueReading from './components/ContinueReading.vue'
import ExperimentIndex from './components/ExperimentIndex.vue'
import PinoutPanel from './components/PinoutPanel.vue'

import SiteFooter from './components/SiteFooter.vue'
import HomeSections from './components/HomeSections.vue'
import { data as counts } from './counts.data'

// The home page's section strip (counts from the pages) and the footer (home page only)
const sections = [
  { title: 'Experiments', meta: `${counts.experiments} experiments`, text: 'GPIO, the LCD and keypad, ADC, timers, PWM motors, encoders, steppers and UART.', href: '/experiments/' },
  { title: 'Setup', meta: 'STM32CubeIDE', text: 'Install STM32CubeIDE, create a project and learn the build, flash and debug loop.', href: '/setup/' },
  { title: 'Board pinout', meta: 'F407 Discovery · F411 Nucleo', text: 'Every header pin, what the board wires to it, and its timer, ADC and bus functions.', href: '/setup/pinout' },
  { title: 'Lab manual', meta: 'PDF', text: "The department's full manual, to print or read offline.", href: '/ENCS4101-Manual.pdf', ext: true },
]
const footer = {
  code: 'ENCS4101',
  name: 'Embedded Systems Laboratory',
  repo: 'ECE-Birzeit/encs4101',
  columns: [
    { title: 'Course', links: [
      { text: 'Experiments', href: '/experiments/' },
      { text: 'Setup guide', href: '/setup/' },
      { text: 'Board pinout', href: '/setup/pinout' },
    ] },
    { title: 'Downloads', links: [
      { text: 'Lab manual (PDF)', href: '/ENCS4101-Manual.pdf', ext: true },
      { text: 'STM32CubeIDE', href: 'https://www.st.com/en/development-tools/stm32cubeide.html', ext: true },
    ] },
    { title: 'Project', links: [
      { text: 'All ECE labs', href: 'https://birzeit.me/', ext: true },
      { text: 'Source on GitHub', href: 'https://github.com/ECE-Birzeit/encs4101', ext: true },
      { text: 'Report a problem', href: 'https://github.com/ECE-Birzeit/encs4101/issues', ext: true },
    ] },
  ],
}

export default {
  extends: DefaultTheme,
  Layout() {
    return h(DefaultTheme.Layout, null, {
      'home-hero-actions-after': () => h(ContinueReading, { lab: 'encs4101', mode: 'card' }),
      'home-features-after': () => h(HomeSections, { items: sections }),
      'doc-before': () => h(JumpToProcedure),
      'layout-bottom': () => [
        h(RegisterSW),
        h(ContinueReading, { lab: 'encs4101', mode: 'track' }),
        h(PinoutPanel, { boards: [{ key: 'f407-discovery', label: 'F407 Discovery' }, { key: 'f411-nucleo', label: 'F411 Nucleo' }], width: 2000 }),
        h(SiteFooter, footer),
      ],
    })
  },
  enhanceApp({ app }) {
    app.component('ExperimentIndex', ExperimentIndex)
  },
} satisfies Theme
