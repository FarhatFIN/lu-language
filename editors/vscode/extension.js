'use strict';

const vscode = require('vscode');
const childProcess = require('node:child_process');
const fs = require('node:fs');
const os = require('node:os');
const path = require('node:path');
const {
  byteColumnRange,
  expandVariables,
  mergeIncludePaths,
  outputPathFor,
  parseDiagnosticLine
} = require('./src/core');

let diagnosticCollection;
let outputChannel;
const diagnosticsBySource = new Map();
const checkGenerationBySource = new Map();
const checkTimersBySource = new Map();

function workspaceFolderFor(document) {
  return vscode.workspace.getWorkspaceFolder(document.uri)?.uri.fsPath || '';
}

function configurationFor(document) {
  return vscode.workspace.getConfiguration('lu', document.uri);
}

function compilerFor(document) {
  const configuration = configurationFor(document);
  const workspaceFolder = workspaceFolderFor(document);
  const fileDirname = path.dirname(document.uri.fsPath);
  const configured = expandVariables(
    configuration.get('compilerPath', 'luc'),
    workspaceFolder,
    fileDirname
  );

  if (configured === 'luc' && workspaceFolder) {
    const localCompiler = path.join(workspaceFolder, 'src', 'luc');
    if (fs.existsSync(localCompiler)) {
      return localCompiler;
    }
  }
  return configured;
}

function environmentFor(document) {
  const configuration = configurationFor(document);
  const workspaceFolder = workspaceFolderFor(document);
  const fileDirname = path.dirname(document.uri.fsPath);
  const includePaths = configuration
    .get('includePaths', [])
    .map((entry) => expandVariables(entry, workspaceFolder, fileDirname));
  const environment = Object.fromEntries(
    Object.entries(process.env).filter((entry) => entry[1] !== undefined)
  );
  const merged = mergeIncludePaths(environment.LU_INCLUDE || '', includePaths);
  if (merged) {
    environment.LU_INCLUDE = merged;
  }
  return environment;
}

function runProcess(executable, args, options) {
  return new Promise((resolve) => {
    let stdout = '';
    let stderr = '';
    const process = childProcess.spawn(executable, args, {
      cwd: options.cwd,
      env: options.env,
      shell: false,
      windowsHide: true
    });

    process.stdout.setEncoding('utf8');
    process.stderr.setEncoding('utf8');
    process.stdout.on('data', (chunk) => { stdout += chunk; });
    process.stderr.on('data', (chunk) => { stderr += chunk; });
    process.on('error', (error) => resolve({ code: null, error, stdout, stderr }));
    process.on('close', (code) => resolve({ code, error: null, stdout, stderr }));
  });
}

function activeLuDocument() {
  const editor = vscode.window.activeTextEditor;
  if (!vscode.workspace.isTrusted) {
    vscode.window.showWarningMessage('Trust this workspace before running luc.');
    return null;
  }
  if (!editor || editor.document.languageId !== 'lu' || editor.document.uri.scheme !== 'file') {
    vscode.window.showWarningMessage('Open a saved Lu file first.');
    return null;
  }
  return editor.document;
}

async function ensureSaved(document) {
  if (!document.isDirty) {
    return true;
  }
  return document.save();
}

function diagnosticUri(file, document, cwd, checkedSourcePath) {
  if (!file) {
    return document.uri;
  }
  const resolved = path.isAbsolute(file) ? file : path.resolve(cwd, file);
  if (path.resolve(resolved) === path.resolve(checkedSourcePath)) {
    return document.uri;
  }
  return vscode.Uri.file(resolved);
}

function clearDiagnosticsFor(document) {
  const sourceKey = document.uri.toString();
  const previous = diagnosticsBySource.get(sourceKey);
  diagnosticsBySource.delete(sourceKey);
  if (!previous) {
    return;
  }
  for (const uriKey of previous.keys()) {
    refreshDiagnosticUri(uriKey);
  }
}

function refreshDiagnosticUri(uriKey) {
  const diagnostics = [];
  let uri = null;
  for (const sourceDiagnostics of diagnosticsBySource.values()) {
    const entry = sourceDiagnostics.get(uriKey);
    if (entry) {
      uri = entry.uri;
      diagnostics.push(...entry.diagnostics);
    }
  }
  if (uri) {
    diagnosticCollection.set(uri, diagnostics);
  } else {
    diagnosticCollection.delete(vscode.Uri.parse(uriKey));
  }
}

async function publishDiagnostics(document, cwd, checkedSourcePath, stderr, exitCode, stillCurrent = () => true) {
  const files = new Map();
  const grouped = new Map();
  for (const line of stderr.split(/\r?\n/)) {
    const parsed = parseDiagnosticLine(line);
    if (!parsed) {
      continue;
    }
    const uri = diagnosticUri(parsed.file, document, cwd, checkedSourcePath);
    const key = uri.toString();
    const severity = parsed.severity === 'warning'
      ? vscode.DiagnosticSeverity.Warning
      : vscode.DiagnosticSeverity.Error;
    let [start, end] = [0, Number.MAX_SAFE_INTEGER];
    if (parsed.byteColumn !== undefined) {
      const open = vscode.workspace.textDocuments.find((item) => item.uri.toString() === key);
      let text;
      if (open && parsed.line < open.lineCount) {
        text = open.lineAt(parsed.line).text;
      } else if (!open) {
        if (!files.has(key)) {
          try {
            files.set(key, (await fs.promises.readFile(uri.fsPath, 'utf8')).split(/\r?\n/));
          } catch {
            files.set(key, []);
          }
        }
        text = files.get(key)[parsed.line];
      }
      if (text !== undefined) [start, end] = byteColumnRange(text, parsed.byteColumn);
    }
    const range = new vscode.Range(parsed.line, start, parsed.line, end);
    const diagnostic = new vscode.Diagnostic(range, parsed.message, severity);
    diagnostic.source = 'luc';
    if (!grouped.has(key)) {
      grouped.set(key, { uri, diagnostics: [] });
    }
    grouped.get(key).diagnostics.push(diagnostic);
  }

  if (exitCode !== 0 && grouped.size === 0) {
    const diagnostic = new vscode.Diagnostic(
      new vscode.Range(0, 0, 0, Number.MAX_SAFE_INTEGER),
      `luc exited with code ${exitCode}; see the Lu output channel`,
      vscode.DiagnosticSeverity.Error
    );
    diagnostic.source = 'luc';
    grouped.set(document.uri.toString(), { uri: document.uri, diagnostics: [diagnostic] });
  }

  if (!stillCurrent()) return;
  clearDiagnosticsFor(document);
  if (grouped.size > 0) {
    diagnosticsBySource.set(document.uri.toString(), grouped);
    for (const uriKey of grouped.keys()) {
      refreshDiagnosticUri(uriKey);
    }
  }
}

function appendProcessOutput(title, result) {
  outputChannel.appendLine(`\n> ${title}`);
  if (result.stdout) {
    outputChannel.append(result.stdout);
  }
  if (result.stderr) {
    outputChannel.append(result.stderr);
  }
}

async function checkDocument(document, interactive) {
  if (!vscode.workspace.isTrusted || document.languageId !== 'lu' || document.uri.scheme !== 'file') {
    return false;
  }
  const sourceKey = document.uri.toString();
  const generation = (checkGenerationBySource.get(sourceKey) || 0) + 1;
  checkGenerationBySource.set(sourceKey, generation);

  const compiler = compilerFor(document);
  const cwd = path.dirname(document.uri.fsPath);
  let checkedSourcePath = document.uri.fsPath;
  let temporaryDirectory;
  let result;
  try {
    // Use the real path when clean. For dirty text, luc also searches cwd
    // for quoted/sibling includes; its diagnostics are mapped back below.
    if (document.isDirty) {
      const snapshot = document.getText();
      temporaryDirectory = await fs.promises.mkdtemp(path.join(os.tmpdir(), 'lu-vscode-'));
      checkedSourcePath = path.join(temporaryDirectory, path.basename(document.uri.fsPath));
      await fs.promises.writeFile(checkedSourcePath, snapshot, 'utf8');
    }
    result = await runProcess(compiler, ['--check', checkedSourcePath], {
      cwd, env: environmentFor(document)
    });
  } catch (error) {
    result = { code: null, error, stdout: '', stderr: '' };
  } finally {
    if (temporaryDirectory) {
      await fs.promises.rm(temporaryDirectory, { recursive: true, force: true }).catch((error) =>
        outputChannel.appendLine(`Cannot remove Lu diagnostic snapshot: ${error.message}`));
    }
  }

  appendProcessOutput(`${compiler} --check ${document.uri.fsPath}`, result);
  if (checkGenerationBySource.get(sourceKey) !== generation) {
    return false;
  }
  if (result.error) {
    clearDiagnosticsFor(document);
    const message = `Lu check could not run: ${result.error.message}`;
    outputChannel.appendLine(message);
    if (interactive) {
      vscode.window.showErrorMessage(message);
      outputChannel.show(true);
    }
    return false;
  }

  const stillCurrent = () => checkGenerationBySource.get(sourceKey) === generation;
  await publishDiagnostics(document, cwd, checkedSourcePath, result.stderr, result.code, stillCurrent);
  if (!stillCurrent()) return false;
  if (interactive) {
    if (result.code === 0) {
      vscode.window.showInformationMessage('Lu check passed.');
    } else {
      vscode.window.showErrorMessage('Lu check failed.');
      outputChannel.show(true);
    }
  }
  return result.code === 0;
}

async function buildDocument(backend) {
  const document = activeLuDocument();
  if (!document || !(await ensureSaved(document))) {
    return;
  }

  const suggestedPath = outputPathFor(document.uri.fsPath, backend);
  const target = await vscode.window.showSaveDialog({
    defaultUri: vscode.Uri.file(suggestedPath),
    filters: backend === 'c' ? { 'C source': ['c'] } : undefined,
    saveLabel: backend === 'c' ? 'Emit C11' : 'Build ELF'
  });
  if (!target) {
    return;
  }
  if (path.resolve(target.fsPath) === path.resolve(document.uri.fsPath)) {
    vscode.window.showErrorMessage('The output path must not overwrite the Lu source file.');
    return;
  }

  const configuration = configurationFor(document);
  const optimization = configuration.get('optimizationLevel', 2);
  const compiler = compilerFor(document);
  const args = [`-${backend}`, `-O${optimization}`, document.uri.fsPath, '-o', target.fsPath];
  const cwd = path.dirname(document.uri.fsPath);
  const result = await runProcess(compiler, args, {
    cwd,
    env: environmentFor(document)
  });
  appendProcessOutput(`${compiler} ${args.join(' ')}`, result);

  if (result.error) {
    clearDiagnosticsFor(document);
    vscode.window.showErrorMessage(`Cannot start luc: ${result.error.message}`);
    outputChannel.show(true);
    return;
  }
  await publishDiagnostics(document, cwd, document.uri.fsPath, result.stderr, result.code);
  if (result.code === 0) {
    vscode.window.showInformationMessage(
      backend === 'c' ? `C11 written to ${target.fsPath}` : `ELF written to ${target.fsPath}`
    );
  } else {
    vscode.window.showErrorMessage('Lu build failed.');
    outputChannel.show(true);
  }
}

async function runNative() {
  const document = activeLuDocument();
  if (!document || !(await ensureSaved(document))) {
    return;
  }

  const compiler = compilerFor(document);
  const optimization = configurationFor(document).get('optimizationLevel', 2);
  const execution = new vscode.ProcessExecution(
    compiler,
    [`-O${optimization}`, document.uri.fsPath, 'make'],
    {
      cwd: path.dirname(document.uri.fsPath),
      env: environmentFor(document)
    }
  );
  const task = new vscode.Task(
    { type: 'lu', task: 'run' },
    vscode.workspace.getWorkspaceFolder(document.uri) || vscode.TaskScope.Global,
    `Run ${path.basename(document.uri.fsPath)}`,
    'Lu',
    execution
  );
  task.presentationOptions = {
    clear: true,
    echo: true,
    focus: true,
    panel: vscode.TaskPanelKind.Dedicated,
    reveal: vscode.TaskRevealKind.Always
  };
  await vscode.tasks.executeTask(task);
}

function diagnosticsEnabled(document) {
  return configurationFor(document).get('diagnostics.enable', true);
}

function invalidateCheck(document) {
  const sourceKey = document.uri.toString();
  checkGenerationBySource.set(sourceKey, (checkGenerationBySource.get(sourceKey) || 0) + 1);
}

function cancelScheduledCheck(document) {
  const sourceKey = document.uri.toString();
  const timer = checkTimersBySource.get(sourceKey);
  if (timer) {
    clearTimeout(timer);
    checkTimersBySource.delete(sourceKey);
  }
}

function scheduleDocumentCheck(document) {
  if (document.languageId !== 'lu' || document.uri.scheme !== 'file') {
    return;
  }
  cancelScheduledCheck(document);
  invalidateCheck(document);
  if (!diagnosticsEnabled(document)) {
    clearDiagnosticsFor(document);
    return;
  }
  const sourceKey = document.uri.toString();
  const delay = configurationFor(document).get('diagnostics.debounceMs', 350);
  const timer = setTimeout(() => {
    checkTimersBySource.delete(sourceKey);
    void checkDocument(document, false);
  }, delay);
  checkTimersBySource.set(sourceKey, timer);
}

function activate(context) {
  diagnosticCollection = vscode.languages.createDiagnosticCollection('lu');
  outputChannel = vscode.window.createOutputChannel('Lu');
  context.subscriptions.push(diagnosticCollection, outputChannel);

  context.subscriptions.push(
    vscode.commands.registerCommand('lu.check', async () => {
      const document = activeLuDocument();
      if (document) {
        await checkDocument(document, true);
      }
    }),
    vscode.commands.registerCommand('lu.buildNative', () => buildDocument('n')),
    vscode.commands.registerCommand('lu.emitC', () => buildDocument('c')),
    vscode.commands.registerCommand('lu.runNative', runNative),
    vscode.workspace.onDidSaveTextDocument((document) => {
      if (diagnosticsEnabled(document)) {
        cancelScheduledCheck(document);
        void checkDocument(document, false);
      }
    }),
    vscode.workspace.onDidChangeTextDocument((event) => {
      scheduleDocumentCheck(event.document);
    }),
    vscode.workspace.onDidOpenTextDocument((document) => {
      if (diagnosticsEnabled(document)) {
        void checkDocument(document, false);
      }
    }),
    vscode.workspace.onDidCloseTextDocument((document) => {
      const sourceKey = document.uri.toString();
      cancelScheduledCheck(document);
      invalidateCheck(document);
      clearDiagnosticsFor(document);
    }),
    vscode.workspace.onDidChangeConfiguration((event) => {
      if (!event.affectsConfiguration('lu')) {
        return;
      }
      for (const editor of vscode.window.visibleTextEditors) {
        const document = editor.document;
        if (diagnosticsEnabled(document)) {
          scheduleDocumentCheck(document);
        } else {
          cancelScheduledCheck(document);
          invalidateCheck(document);
          clearDiagnosticsFor(document);
        }
      }
    })
  );

  const activeDocument = vscode.window.activeTextEditor?.document;
  if (activeDocument && diagnosticsEnabled(activeDocument)) {
    void checkDocument(activeDocument, false);
  }
}

function deactivate() {
  for (const timer of checkTimersBySource.values()) {
    clearTimeout(timer);
  }
  checkTimersBySource.clear();
  checkGenerationBySource.clear();
  diagnosticsBySource.clear();
}

module.exports = { activate, deactivate };
