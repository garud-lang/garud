
 // @ts-check
import { defineConfig } from 'astro/config';
import starlight from '@astrojs/starlight';
import { readFileSync } from 'node:fs';
import rehypeBaseLinks from './plugins/rehype-base-links.mjs';

// Garud's TextMate grammar (shared with the VS Code extension) powers
// syntax highlighting for every ```garud fence on this site.
const garudGrammar = JSON.parse(
  readFileSync(new URL('./src/grammars/garud.tmLanguage.json', import.meta.url), 'utf-8'),
);

// Code themes for the two modes. Scopes match the Garud grammar: gold keywords, jade types, ember built-ins.
const tokenRules = (c) => [
  { scope: ['comment'], settings: { foreground: c.muted, fontStyle: 'italic' } },
  { scope: ['keyword', 'storage.modifier', 'keyword.operator.word'], settings: { foreground: c.key } },
  { scope: ['storage.type', 'support.type', 'entity.name.type'], settings: { foreground: c.type } },
  { scope: ['entity.name.function'], settings: { foreground: c.ink, fontStyle: 'bold' } },
  { scope: ['entity.name.function.call'], settings: { foreground: c.ink } },
  { scope: ['support.function'], settings: { foreground: c.fn } },
  { scope: ['string', 'punctuation.definition.string'], settings: { foreground: c.str } },
  { scope: ['constant.character.escape'], settings: { foreground: c.key } },
  { scope: ['constant.numeric', 'constant.language'], settings: { foreground: c.num } },
  { scope: ['keyword.operator', 'punctuation.accessor'], settings: { foreground: c.op } },
  { scope: ['punctuation'], settings: { foreground: c.muted } },
  { scope: ['variable', 'variable.other.property'], settings: { foreground: c.ink } },
  { scope: ['invalid'], settings: { foreground: c.fn, fontStyle: 'underline' } },
];

const obsidian = {
  name: 'garud-obsidian',
  type: 'dark',
  colors: { 'editor.background': '#1f1c19', 'editor.foreground': '#e9dfcb' },
  tokenColors: tokenRules({
    muted: '#8f8579',
    key: '#f2b84b',
    type: '#6fb0a3',
    ink: '#e9dfcb',
    fn: '#f08a62',
    str: '#e3a57f',
    num: '#f5d28a',
    op: '#bdb2a2',
  }),
};

const manuscript = {
  name: 'garud-manuscript',
  type: 'light',
  colors: { 'editor.background': '#e8dfcd', 'editor.foreground': '#2c261d' },
  tokenColors: tokenRules({
    muted: '#6c6252',
    key: '#8a5a0a',
    type: '#3a6a61',
    ink: '#2c261d',
    fn: '#b23e12',
    str: '#9a4b26',
    num: '#7a5a10',
    op: '#4b4336',
  }),
};

const REPO = 'https://github.com/garud-lang/garud';
const DOCS_REPO = 'https://github.com/garud-lang/garud';

export default defineConfig({
  site: 'https://garud-lang.github.io',
  base: '/garud',

  markdown: {
    rehypePlugins: [[rehypeBaseLinks, { base: '/garud' }]],
  },

  integrations: [
    starlight({
      title: 'Garud',
      description:
        'An experimental programming language exploring a modern approach to backend development.',
      logo: {
        src: './src/assets/garud-mark.png',
        alt: '',
      },
      favicon: '/favicon.svg',
      customCss: ['./src/styles/custom.css'],
      head: [
        { tag: 'link', attrs: { rel: 'preconnect', href: 'https://fonts.googleapis.com' } },
        { tag: 'link', attrs: { rel: 'preconnect', href: 'https://fonts.gstatic.com', crossorigin: '' } },
        {
          tag: 'link',
          attrs: {
            rel: 'stylesheet',
            href: 'https://fonts.googleapis.com/css2?family=Alegreya:wght@500;700;800&family=Atkinson+Hyperlegible:ital,wght@0,400;0,700;1,400&family=JetBrains+Mono:wght@400;500&display=swap',
          },
        },
      ],
      lastUpdated: true,
      pagination: true,
      social: [{ icon: 'github', label: 'GitHub', href: REPO }],
      editLink: {
        baseUrl: `${DOCS_REPO}/edit/main/docs/src/content/docs/`,
      },
      expressiveCode: {
        themes: [obsidian, manuscript],
        useStarlightUiThemeColors: true,
        shiki: {
          langs: [{ ...garudGrammar, name: 'garud', aliases: ['grd'] }],
        },
        styleOverrides: {
          borderRadius: '5px',
          codeFontFamily: "'JetBrains Mono', ui-monospace, 'SFMono-Regular', Menlo, Consolas, monospace",
          codeFontSize: '0.84rem',
        },
      },
      sidebar: [
        {
          label: 'Getting started',
          items: [
            'getting-started/introduction',
            'getting-started/installation',
            'getting-started/hello-world',
            'getting-started/editor-setup',
          ],
        },
        {
          label: 'Language guide',
          items: [
            'language/syntax',
            'language/types',
            'language/variables',
            'language/operators',
            'language/control-flow',
            'language/tasks',
            'language/shapes',
            'language/arrays-and-strings',
          ],
        },
        {
          label: 'Examples',
          items: ['examples/overview'],
        },
        {
          label: 'Projects',
          items: [
            'projects/route-handler',
            'projects/calculator',
            'projects/bubble-sort',
            'projects/geometry',
          ],
        },
        {
          label: 'Reference',
          items: [
            'reference/keywords',
            'reference/builtins',
            'reference/rules',
            'reference/cli',
            'reference/diagnostics',
            'reference/error-codes',
          ],
        },
        {
          label: 'Project',
          items: [
            { slug: 'project/beta', badge: { text: 'Beta', variant: 'caution' } },
            { label: 'Releases', link: `${REPO}/releases`, attrs: { target: '_blank', rel: 'noopener' } },
          ],
        },
      ],
    }),
  ],
});
