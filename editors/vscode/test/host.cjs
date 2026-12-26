'use strict';
// Run with test/host.sh. Do not edit any documents outside its disposable workspace.
const vscode = require('vscode');
const fs = require('node:fs/promises');
const path = require('node:path');
const assert = require('node:assert/strict');

exports.run = async function () {
  const dir = process.env.LU_VSCODE_FIXTURE;
  assert.ok(dir && vscode.workspace.workspaceFolders[0].uri.fsPath === dir);
  const ext = vscode.extensions.getExtension('farhatfin.lu-language');
  assert.equal(ext.packageJSON.version, '0.3.0');
  await ext.activate();
  const uri = vscode.Uri.file(path.join(dir, 'Мой модуль.lu'));
  const child = vscode.Uri.file(path.join(dir, 'sibling.lu'));
  const source = 'include <sibling>\nfn value() string { return string(other()) }\n';
  await fs.writeFile(child.fsPath, 'fn other() int { return 7 }\n');
  await fs.writeFile(uri.fsPath, source);
  const doc = await vscode.workspace.openTextDocument(uri);
  assert.equal(doc.languageId, 'lu');
  const editor = await vscode.window.showTextDocument(doc);
  const diagnostics = (u) => vscode.languages.getDiagnostics(u).filter((d) => d.source === 'luc');
  await vscode.commands.executeCommand('lu.check');
  assert.equal(diagnostics(uri).length, 0, 'real compiler accepts a library without main');
  const bad = '    /* Ю 🚀 */ return missing';
  const dirty = 'include <sibling>\nfn value() int {\n' + bad + '\n}\n';
  const replace = (s) => editor.edit((e) => e.replace(
    new vscode.Range(new vscode.Position(0,0), doc.positionAt(doc.getText().length)), s
  ));
  await replace(dirty);
  assert.ok(doc.isDirty);
  await vscode.commands.executeCommand('lu.check');
  const [err] = diagnostics(uri);
  assert.match(err.message, /undeclared name 'missing'/);
  assert.equal(err.range.start.line, 2);
  assert.equal(err.range.start.character, bad.indexOf('missing'));
  assert.equal(err.range.end.character, bad.indexOf('missing') + 1);
  assert.equal(await fs.readFile(uri.fsPath, 'utf8'), source);
  await replace(source + '// stays dirty\n');
  await vscode.commands.executeCommand('lu.check');
  assert.equal(diagnostics(uri).length, 0);
  const badImport = '    /* ё */ return missing_child';
  await fs.writeFile(child.fsPath, 'fn other() int {\n' + badImport + '\n}\n');
  await vscode.commands.executeCommand('lu.check');
  const [dep] = diagnostics(child);
  assert.match(dep.message, /undeclared name 'missing_child'/);
  assert.equal(dep.range.start.line, 1);
  assert.equal(dep.range.start.character, badImport.indexOf('missing_child'));
  assert.equal(diagnostics(uri).length, 0);
  await fs.writeFile(child.fsPath, 'fn other() int { return 7 }\n');
  await vscode.commands.executeCommand('lu.check');
  assert.equal(diagnostics(child).length, 0);
  assert.deepEqual((await fs.readdir(dir)).sort(), ['.vscode','sibling.lu','src','Мой модуль.lu'].sort());
  await fs.writeFile(path.join(path.dirname(dir), 'passed'), 'LU_HOST_PASS\n');
  console.log('LU_HOST_PASS: activation; library --check; dirty buffer; relative include; UTF-8/UTF-16; imported error; clear errors; no output files');
};
