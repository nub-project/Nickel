// @ts-check
import { defineConfig } from 'astro/config';
import starlight from '@astrojs/starlight';

export default defineConfig({
	site: 'https://nub-project.github.io',
	base: '/Nickel',
	integrations: [
		starlight({
			title: 'Nickel',
			logo: { src: './src/assets/icon.png' },
			favicon: '/favicon.png',
			customCss: ['./src/styles/custom.css'],
			social: [{ icon: 'github', label: 'GitHub', href: 'https://github.com/nub-project/Nickel' }],
			// Shiki has no Nickel grammar; TypeScript is the closest one.
			expressiveCode: { shiki: { langAlias: { nl: 'typescript', 'nl-fragment': 'typescript' } } },
			sidebar: [
				{ label: 'Getting started', items: [{ autogenerate: { directory: 'getting-started' } }] },
				{ label: 'Language', items: [{ autogenerate: { directory: 'language' } }] },
				{ label: 'Standard library', items: [{ autogenerate: { directory: 'standard-library' } }] },
				{ label: 'Tools', items: [{ autogenerate: { directory: 'tools' } }] },
				{ label: 'Reference', items: [{ autogenerate: { directory: 'reference' } }] },
			],
		}),
	],
});
