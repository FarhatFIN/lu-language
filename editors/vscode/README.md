# Lu Language for Visual Studio Code

**Русский** | [English](README.en.md)

Подсветка, диагностика и команды сборки для Lu.

Версия 0.3.0 работает с самохостинговым `luc` из этого репозитория.
Проверка использует `luc --check`: модулям не нужен `main`, файл C или ELF
не создаётся. При вводе проверяется копия несохранённого текста с поиском
соседних include-файлов; ошибки относятся к исходному файлу и позиции.
Позиции учитывают UTF-8 в исходнике, в том числе кириллицу перед ошибкой.
В недоверенном workspace доступны только подсветка и сниппеты. Новые
сниппеты: `tostr` (явный `string(...)`), `incstr`, `loop`.

## Возможности

- подсветка `.lu`: типы, функции, `include`, `pack`, потоки и встроенные функции;
- комментарии, пары скобок, автоотступ и сниппеты;
- realtime-диагностика несохранённого текста через реальный `luc`;
- подчёркивание ошибок в редакторе и вывод в панель Problems;
- команды `Lu: Check Current File`, `Lu: Build Native ELF`,
  `Lu: Emit C11` и `Lu: Run Current File (Native)`;
- передача `LU_INCLUDE` и дополнительных include-каталогов.

## Локальный запуск

1. Соберите `luc` из корня репозитория: `make`.
2. Откройте `editors/vscode` в VS Code.
3. Нажмите `F5` и откройте `.lu`-файл в Extension Development Host.

Если в workspace есть `src/luc`, расширение найдёт его автоматически. Для
другого workspace укажите:

```json
{
  "lu.compilerPath": "/path/to/luc"
}
```

## Сборка VSIX

```sh
cd editors/vscode
npm test
npx @vscode/vsce package
code --install-extension lu-language-0.3.0.vsix
```

VSIX не содержит компилятор. Путь к `luc` задаётся через `lu.compilerPath`.

## Настройки

| Ключ | По умолчанию | Назначение |
|---|---|---|
| `lu.compilerPath` | `luc` | Путь к компилятору |
| `lu.optimizationLevel` | `2` | Подсказка оптимизации C-бэкенду |
| `lu.includePaths` | `[]` | Дополнительные каталоги `LU_INCLUDE` |
| `lu.diagnostics.enable` | `true` | Realtime-проверка открытого текста |
| `lu.diagnostics.debounceMs` | `350` | Задержка проверки после ввода, мс |

`lu.compilerPath` и `lu.includePaths` поддерживают `${workspaceFolder}` и `${fileDirname}`.

## Ограничения

- Расширение не реализует отдельный парсер и доверяет диагностику `luc`.
- Native build/run требует Linux x86-64; C11 можно выдать отдельно.
- Компилятор запускается после паузы во вводе, а не на каждую клавишу.

Лицензия: Apache-2.0.
