import { defineConfig } from 'vitepress'

export default defineConfig({
  lang: 'en-US',
  title: 'From Program to System',
  description: 'A learning path from program execution to distributed systems',
  base: '/program-to-system/',
  themeConfig: {
    nav: [
      { text: 'Learning Path', link: '/01-execution/' },
      { text: 'Examples', link: '/examples' },
      { text: 'Capstone', link: '/capstone' },
      { text: 'Community', link: '/community' }
    ],
    search: {
      provider: 'local'
    },
    sidebar: [
      {
        text: 'Learning Path',
        items: [
          {
            text: '01 Execution',
            link: '/01-execution/',
            collapsed: false,
            items: [
              { text: '1. Build a Program', link: '/01-execution/01-source-to-executable' },
              { text: '2. Read Its Instructions', link: '/01-execution/02-instructions-and-control-flow' },
              { text: '3. Follow a Function Call', link: '/01-execution/03-function-calls-and-abi' },
              { text: '4. Run and Exit', link: '/01-execution/04-loading-and-runtime' },
              { text: 'References', link: '/01-execution/references' }
            ]
          },
          {
            text: '02 Processes',
            link: '/02-processes/',
            collapsed: false,
            items: [
              { text: '1. Meet a Running Process', link: '/02-processes/01-process-model' },
              { text: '2. Create and Finish a Child', link: '/02-processes/02-process-lifecycle' },
              { text: "3. Collect the Child's Output", link: '/02-processes/03-process-communication' },
              { text: '4. Ask the Operating System', link: '/02-processes/04-system-calls' },
              { text: '5. Compare Processes with Threads', link: '/02-processes/05-threads-and-scheduling' },
              { text: 'References', link: '/02-processes/references' }
            ]
          },
          { text: '03 Memory', link: '/03-memory/' },
          { text: '04 Concurrency', link: '/04-concurrency/' },
          { text: '05 Networking', link: '/05-networking/' },
          { text: '06 Storage', link: '/06-storage/' },
          { text: '07 Distributed Systems', link: '/07-distributed/' }
        ]
      },
      {
        text: 'Resources',
        items: [
          { text: 'Examples', link: '/examples' },
          { text: 'Distributed Key-Value Store', link: '/capstone' },
          { text: 'Community Notes', link: '/community' }
        ]
      }
    ],
    socialLinks: [
      { icon: 'github', link: 'https://github.com/jingxiang-z/program-to-system' }
    ],
    editLink: {
      pattern: 'https://github.com/jingxiang-z/program-to-system/edit/main/docs/:path'
    },
    footer: {
      copyright: 'Documentation licensed under CC BY 4.0. Source code licensed under MIT.'
    }
  }
})
