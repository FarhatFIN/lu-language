'use strict';

const path = require('node:path');

function parseDiagnosticLine(line) {
  // Prefer the two-coordinate form before the historical line-only format.
  // Greedy path matching still permits drive letters, spaces and colons in names.
  const located = line.match(/^(.*):(\d+):(\d+):\s*(error|warning):\s*(.+)$/i);
  if (located) {
    return {
      file: located[1], line: Math.max(Number(located[2]) - 1, 0),
      byteColumn: Math.max(Number(located[3]) - 1, 0),
      severity: located[4].toLowerCase(), message: located[5].trim()
    };
  }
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

// luc counts UTF-8 bytes from 1, VS Code counts UTF-16 code units from 0.
// A malformed or out-of-range byte offset snaps to a code point boundary.
function byteColumnRange(text, column) {
  let bytes = 0;
  let start = 0;
  for (const point of text) {
    bytes += Buffer.byteLength(point, 'utf8');
    if (column < bytes) return [start, start + point.length];
    start += point.length;
  }
  return [start, start];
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
  byteColumnRange,
  expandVariables,
  mergeIncludePaths,
  outputPathFor,
  parseDiagnosticLine
};
