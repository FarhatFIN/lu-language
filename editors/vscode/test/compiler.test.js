'use strict';

const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const cp = require('node:child_process');
const snippets = require('../snippets/lu.json');
const luc = process.env.LU_TEST_COMPILER || path.resolve(__dirname, '../../../src/luc');

function expand(body) {
  return [body].flat().join('\n').replace(/\$\{\d+(?::([^}]*))?\}/g, (_, value) => value || '');
}

test('self-hosted luc accepts all snippet examples with their default values',
  { skip: !fs.existsSync(luc) && 'build src/luc or set LU_TEST_COMPILER to run' }, (t) => {
    const dir = fs.mkdtempSync(path.join(os.tmpdir(),'lu-vscode-snips-'));
    t.after(() => fs.rmSync(dir, {recursive:true, force:true}));
    for (const [name, snippet] of Object.entries(snippets)) {
      let code = expand(snippet.body);
      if (snippet.prefix === 'tostr') code = 'vid text: string = ' + code;
      if (['var','vid','for','if','loop'].includes(snippet.prefix)) {
        code = 'fn example() {\nvid condition: bool = true\n' + code + '\n}\n';
      }
      const file = path.join(dir,'example.lu');
      fs.writeFileSync(file, code + '\n');
      const run = cp.spawnSync(luc, ['--check', file], {encoding:'utf8', cwd:dir});
      assert.equal(run.status, 0, name + ': ' + run.stderr);
    }
  });
