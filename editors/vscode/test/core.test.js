'use strict';

const assert = require('node:assert/strict');
const path = require('node:path');
const test = require('node:test');
const {
  expandVariables,
  mergeIncludePaths,
  outputPathFor,
  parseDiagnosticLine
} = require('../src/core');

test('parses a standard luc error with spaces in the path', () => {
  assert.deepEqual(
    parseDiagnosticLine('/tmp/Lu Project/main.lu:12: error: missing return'),
    {
      file: '/tmp/Lu Project/main.lu',
      line: 11,
      severity: 'error',
      message: 'missing return'
    }
  );
});

test('parses Windows paths without losing the drive prefix', () => {
  assert.deepEqual(
    parseDiagnosticLine('C:\\work\\main.lu:3: warning: example'),
    {
      file: 'C:\\work\\main.lu',
      line: 2,
      severity: 'warning',
      message: 'example'
    }
  );
});

test('parses internal warnings and ignores compiler progress', () => {
  assert.deepEqual(parseDiagnosticLine('[LU WARN] line 7: unused value'), {
    file: null,
    line: 6,
    severity: 'warning',
    message: 'unused value'
  });
  assert.equal(parseDiagnosticLine("[luc] compiling 'main.lu'"), null);
});

test('expands supported configuration variables', () => {
  assert.equal(
    expandVariables('${workspaceFolder}/src/luc:${fileDirname}', '/repo', '/repo/app'),
    '/repo/src/luc:/repo/app'
  );
});

test('merges include paths without duplicates', () => {
  assert.equal(mergeIncludePaths('/a:/b', ['/b', '/c'], ':'), '/a:/b:/c');
});

test('derives native and C output paths', () => {
  assert.equal(outputPathFor('/repo/main.lu', 'n'), path.join('/repo', 'main'));
  assert.equal(outputPathFor('/repo/main.lu', 'c'), path.join('/repo', 'main.c'));
});

test('parses self-hosted compiler coordinates, not mistaking a column for a line', () => {
  assert.deepEqual(parseDiagnosticLine('/tmp/Мой: путь/main.lu:3:27: error: implicit conversion'), {
    file: '/tmp/Мой: путь/main.lu', line: 2, byteColumn: 26, severity: 'error', message: 'implicit conversion'
  });
});

test('maps zero-based UTF-8 offsets to complete UTF-16 code points and end of line', () => {
  const { byteColumnRange } = require('../src/core');
  const line = 'aéЛ🚀!';
  for (const [bytes, expected] of [[0,[0,1]],[1,[1,2]],[3,[2,3]],[5,[3,5]],[8,[3,5]],[9,[5,6]],[20,[6,6]]]) {
    assert.deepEqual(byteColumnRange(line, bytes), expected);
  }
  assert.deepEqual(byteColumnRange('', 0), [0,0]);
});
