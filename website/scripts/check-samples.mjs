import { spawnSync } from 'node:child_process';
import { existsSync, mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join, relative, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';

const root = fileURLToPath(new URL('../..', import.meta.url));
const docs = join(root, 'website/src/content/docs');

function findCompiler() {
	const candidates = process.env.NICKEL
		? [resolve(process.env.NICKEL)]
		: ['build/nickel', 'build/nickel.exe'].map((path) => join(root, path));
	const found = candidates.find((path) => existsSync(path));
	if (!found) {
		console.error(`No compiler at ${candidates.join(' or ')}; build it or set NICKEL.`);
		process.exit(1);
	}
	return found;
}

function fencedBlocks(text) {
	const blocks = [];
	let open;
	for (const [index, line] of text.split(/\r?\n/).entries()) {
		if (!open) {
			const start = line.match(/^(\s*)(`{3,}|~{3,})\s*([^`]*)$/);
			if (start) {
				const [language, ...words] = start[3].trim().split(/\s+/);
				open = { indent: start[1].length, fence: start[2], language, words, line: index + 1, code: '' };
			}
		} else if (line.trim().startsWith(open.fence) && [...line.trim()].every((c) => c === open.fence[0])) {
			blocks.push(open);
			open = undefined;
		} else {
			const indent = line.length - line.trimStart().length;
			open.code += line.slice(Math.min(indent, open.indent)) + '\n';
		}
	}
	return { blocks, unclosed: open };
}

const compiler = findCompiler();
const scratch = mkdtempSync(join(tmpdir(), 'nickel-samples-'));

function nickel(...args) {
	const result = spawnSync(compiler, ['sample.nl', ...args], {
		cwd: scratch,
		encoding: 'utf8',
		stdio: ['ignore', 'pipe', 'pipe'],
		timeout: 60_000,
	});
	if (result.error) return { status: null, stdout: '', stderr: result.error.message };
	return result;
}

const normalize = (output) => output.replace(/\r\n/g, '\n').replace(/\n+$/, '');

function check(sample, expected) {
	writeFileSync(join(scratch, 'sample.nl'), sample.code);
	const checked = nickel('--check');
	if (checked.status !== 0) return checked.stderr || `--check exited with ${checked.status}`;
	if (!sample.words.includes('run')) return;
	if (expected?.language !== 'text') return 'an "nl run" block needs a "text" block with its output after it';
	const ran = nickel();
	if (ran.status !== 0) return `the program exited with ${ran.status}\n${ran.stderr}`;
	if (normalize(ran.stdout) !== normalize(expected.code))
		return `wrong output\n--- expected\n${normalize(expected.code)}\n--- actual\n${normalize(ran.stdout)}`;
}

let samples = 0;
const failures = [];
try {
	for (const name of readdirSync(docs, { recursive: true }).filter((name) => /\.mdx?$/.test(name)).sort()) {
		const path = join(docs, name);
		const page = relative(root, path).replaceAll('\\', '/');
		const { blocks, unclosed } = fencedBlocks(readFileSync(path, 'utf8'));
		if (unclosed) failures.push(`${page}:${unclosed.line}: the block is not closed`);
		blocks.forEach((block, index) => {
			if (block.language !== 'nl') return;
			samples++;
			const failure = check(block, blocks[index + 1]);
			if (failure) failures.push(`${page}:${block.line}: ${failure.trimEnd()}`);
		});
	}
} finally {
	rmSync(scratch, { recursive: true, force: true });
}

if (samples === 0) failures.push('no "nl" blocks found');
if (failures.length > 0) {
	console.error(failures.join('\n\n'));
	process.exit(1);
}
console.log(`${samples} samples passed`);
