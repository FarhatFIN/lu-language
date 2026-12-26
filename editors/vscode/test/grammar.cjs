'use strict';
// Run with Node + vscode-textmate/vscode-oniguruma, or Electron's bundled
// modules via ELECTRON_RUN_AS_NODE and LU_VSCODE_MODULES=<.../node_modules.asar>.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const dep = (n) => process.env.LU_VSCODE_MODULES ? path.join(process.env.LU_VSCODE_MODULES,n) : n;
const tm = require(dep('vscode-textmate'));
const onig = require(dep('vscode-oniguruma'));
const grammarFile = path.resolve(process.argv[2] || path.join(__dirname,'../syntaxes/lu.tmLanguage.json'));

(async () => {
  const wasm = fs.readFileSync(require.resolve(dep('vscode-oniguruma/release/onig.wasm')));
  await onig.loadWASM(wasm.buffer.slice(wasm.byteOffset, wasm.byteOffset + wasm.byteLength));
  const registry = new tm.Registry({ onigLib: Promise.resolve(onig),
    loadGrammar: async () => tm.parseRawGrammar(fs.readFileSync(grammarFile,'utf8'), grammarFile) });
  const grammar = await registry.loadGrammar('source.lu');
  const scope = (line, word) => {
    const index = line.indexOf(word);
    assert.ok(index >= 0);
    const token = grammar.tokenizeLine(line, tm.INITIAL).tokens.find(t => t.startIndex <= index && t.endIndex > index);
    return token.scopes.at(-1);
  };
  for (const [line, word, expected] of [
    ['vid label: string = string(42)', 'string', 'storage.type.primitive.lu'],
    ['vid ch: char = char(65)', 'char', 'storage.type.primitive.lu'],
    ['vid x: stringish', 'stringish', 'source.lu'],
    ['include <string>', 'string', 'string.quoted.other.include.lu'],
    ['fn run() string {', 'run', 'entity.name.function.lu'],
    ['out << "x\\r\\0" << endl', '\\r', 'constant.character.escape.lu'],
    ['out << «x\\» ещё» << endl', 'ещё', 'string.quoted.other.guillemet.lu'],
    ['// string char include', 'char', 'comment.line.double-slash.lu'],
    ['for i in 0..10 {}', 'in', 'keyword.control.lu'],
    ['in >> line','in','variable.language.stream.lu']
  ]) assert.equal(scope(line,word),expected,line);
  console.log('LU_GRAMMAR_PASS: 10 TextMate/Oniguruma scope assertions');
})().catch(err => { console.error(err); process.exitCode = 1; });
