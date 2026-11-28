'use strict';

const path = require('node:path');

function parseDiagnosticLine(line) {
  const standard = line.match(/^(.*):(\d+):\s*(error|warning):\s*(.+)$/i);
  if (standard) {
    return {
      file: standard[1],
      line: Math.max(Number.parseInt(standard[2], 10) - 1, 0),
      severity: standard[3].toLowerCase(),
      message: standard[4].trim()
    };
  }

  const internalWarning = line.match(/^\[LU WARN\]\s+line\s+(\d+):\s*(.+)$/i);
  if (internalWarning) {
    return {
      file: null,
      line: Math.max(Number.parseInt(internalWarning[1], 10) - 1, 0),
      severity: 'warning',
      message: internalWarning[2].trim()
    };
  }

  return null;
}

function expandVariables(value, workspaceFolder, fileDirname) {
  return value
    .replaceAll('${workspaceFolder}', workspaceFolder || '')
    .replaceAll('${fileDirname}', fileDirname || '');
}

function mergeIncludePaths(existing, additions, delimiter = path.delimiter) {
  const values = [];
  if (existing) {
    values.push(...existing.split(delimiter).filter(Boolean));
  }
  values.push(...additions.filter(Boolean));
  return [...new Set(values)].join(delimiter);
}

function outputPathFor(sourcePath, backend) {
  const parsed = path.parse(sourcePath);
  return path.join(parsed.dir, backend === 'c' ? `${parsed.name}.c` : parsed.name);
}

module.exports = {
  expandVariables,
  mergeIncludePaths,
  outputPathFor,
  parseDiagnosticLine
};
