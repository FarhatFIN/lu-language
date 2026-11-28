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
