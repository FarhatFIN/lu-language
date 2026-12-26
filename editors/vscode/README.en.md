# Lu Language for Visual Studio Code

[Русский](README.md) | **English**

Syntax highlighting, diagnostics, and build commands for Lu.

Version 0.3.0 targets this repository's self-hosted `luc`. Diagnostics run
`luc --check`: modules need no `main` and no C or ELF file is generated.
While editing, a snapshot of unsaved text can still include sibling files;
errors point to the original document and account for UTF-8 byte columns.
Restricted Mode keeps highlighting and snippets but does not run the compiler.
New snippets: `tostr` (explicit `string(...)`), `incstr`, and `loop`.

## Features

- highlighting for Lu types, functions, `include`, `pack`, streams, and built-ins;
- comments, bracket pairs, indentation, and snippets;
- debounced diagnostics for unsaved text through the real `luc` compiler;
- editor squiggles and Problems entries;
- check, native build, C11 emission, and native run commands;
- extra `LU_INCLUDE` directories.

## Local development

1. Build `luc` from the repository root with `make`.
2. Open `editors/vscode` in Visual Studio Code.
3. Press `F5` and open a `.lu` file in the Extension Development Host.

The extension finds `src/luc` when it exists in the workspace. Otherwise set:

```json
{
  "lu.compilerPath": "/path/to/luc"
}
```

## Build the VSIX

```sh
cd editors/vscode
npm test
npx @vscode/vsce package
code --install-extension lu-language-0.3.0.vsix
```

The VSIX does not contain the compiler. Configure it with `lu.compilerPath`.

## Settings

| Key | Default | Purpose |
|---|---|---|
| `lu.compilerPath` | `luc` | Compiler path |
| `lu.optimizationLevel` | `2` | C backend optimisation hint |
| `lu.includePaths` | `[]` | Extra `LU_INCLUDE` directories |
| `lu.diagnostics.enable` | `true` | Realtime checks for open Lu files |
| `lu.diagnostics.debounceMs` | `350` | Delay after editing, in milliseconds |

`lu.compilerPath` and `lu.includePaths` expand `${workspaceFolder}` and
`${fileDirname}`.

## Limits

- Diagnostics come from `luc`; the extension does not maintain another parser.
- Native build and run require Linux x86-64. C11 emission remains available separately.
- Checks run after the configured pause instead of starting on every keystroke.

License: Apache-2.0.
