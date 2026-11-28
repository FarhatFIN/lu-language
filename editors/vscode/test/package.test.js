'use strict';

const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const test = require('node:test');

const root = path.resolve(__dirname, '..');

function readJson(relativePath) {
  return JSON.parse(fs.readFileSync(path.join(root, relativePath), 'utf8'));
}

test('all declarative extension resources are valid JSON', () => {
  readJson('language-configuration.json');
  readJson('snippets/lu.json');
  readJson('syntaxes/lu.tmLanguage.json');
});

test('package contributions point to files in the extension', () => {
  const manifest = readJson('package.json');
  const contributedPaths = [
    manifest.main,
    ...manifest.contributes.languages.map((entry) => entry.configuration),
    ...manifest.contributes.grammars.map((entry) => entry.path),
    ...manifest.contributes.snippets.map((entry) => entry.path)
  ];
  for (const contributedPath of contributedPaths) {
    assert.equal(
      fs.existsSync(path.resolve(root, contributedPath)),
      true,
      `${contributedPath} does not exist`
    );
  }
});

test('package contains license and attribution notices', () => {
  assert.equal(fs.existsSync(path.join(root, 'LICENSE')), true);
  assert.equal(fs.existsSync(path.join(root, 'NOTICE')), true);
});

test('manifest declares the current Lu file extension and commands', () => {
  const manifest = readJson('package.json');
  assert.equal(manifest.version, '0.2.0');
  assert.equal(manifest.contributes.configuration.properties['lu.diagnostics.debounceMs'].default, 350);
  assert.deepEqual(manifest.contributes.languages[0].extensions, ['.lu']);
  assert.deepEqual(
    manifest.contributes.commands.map((entry) => entry.command),
    ['lu.check', 'lu.buildNative', 'lu.emitC', 'lu.runNative']
  );
});
