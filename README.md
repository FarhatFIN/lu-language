<p align="center"><img src="assets/logo.png" alt="Lu" width="160"></p>

<p align="center"><strong>Русский</strong> | <a href="README.en.md">English</a></p>

# Lu

Lu - компилируемый системный язык с явными статическими типами.
[Компилятор на Lu](self-host/README.md) создаёт статический ELF для Linux
x86-64 и может собирать сам себя. Для первой сборки из исходников доступен
компилятор на C в `src/`. Оба компилятора также умеют генерировать C11.

```lu
include <Uios>

fn main() int {
    out << "Привет, Lu!" << endl
    return 0
}
```

Файл сразу начинается с `include` или объявления. Заголовок `Lu` не нужен.

## Быстрый старт

Нужны Linux x86-64, GNU Make и GCC:

```sh
make
./src/luc -h
./src/luc examples/showcase.lu make
```

Нативный бэкенд не зависит от GCC, libc, ассемблера и линкера:

```sh
./src/luc -n examples/showcase.lu -o /tmp/lu-demo
/tmp/lu-demo
```

C-бэкенд выдаёт C11:

```sh
./src/luc -c examples/showcase.lu -o /tmp/lu-demo.c
gcc -O2 -std=c11 /tmp/lu-demo.c -lm -o /tmp/lu-demo-c
/tmp/lu-demo-c
```

## Компилятор на Lu

Компилятор работает на Linux x86-64 с доступным /proc без Python. Для первой
сборки нужен GCC или готовый Lu-компилятор, указанный через
`make self-host SEED=/absolute/path/to/luc`.

```sh
make self-host
./self-host/build/luc examples/showcase.lu -o /tmp/lu-native
/tmp/lu-native
make -C self-host verify-native
```

## Основы языка

```lu
include <Uios>

struct Counter {
    value: int

    fn add(self, step: int) int {
        set self.value = self.value + step
        return self.value
    }
}

fn main() int {
    vid limit: int = 5
    var counter: Counter
    for i in 0..limit {
        out << counter.add(i) << endl
    }
    return 0
}
```

- `vid` - неизменяемая привязка; `var` - изменяемая; `set` - присваивание.
- Тип обязателен: `byte`, `int`, `int64`, `bool`, `str`, `ptr/T`, `T[N]`.
- Функции - `fn`, возврат - `return`, точка входа - `main`.
- Управление - `if`, `else`, `while`, `loop`, `for`, `match`, `break`, `continue`.
- Структуры имеют поля и методы с явным `self`; поля закрыты по умолчанию,
  `pub` открывает доступ снаружи.
- `pack` описывает битовые поля; `Alloc`, `Memcpy`, `Memset`, `Del` - память.
- `include` включает библиотеки с поиском по каталогам и защитой от повторов.

Неявных числовых преобразований, затенения имён и изменяемых глобальных
переменных нет. Условия требуют `bool`. Точки с запятой не используются.

## Системный профиль

Lu может собирать небольшие Linux x86-64 программы в статический
ELF без libc. Для этого доступны `ptr/T`, фиксированные массивы, ручная
память и Linux `syscall`:

```sh
./src/luc -n examples/system.lu -o /tmp/lu-system
/tmp/lu-system
```

Пример `write(2)`, гарантии и ограничения собраны в
[системном руководстве](docs/SYSTEMS.md).

## Потоки

```lu
include <Uios>

fn main() int {
    var number: int = 0
    out << "Число: "
    in >> number
    out << "Получено: " << number << endl
    return 0
}
```

`out`, `err` и `in` работают на обоих бэкендах.
`in.read_int_raw(&x)` читает до четырёх байтов в `int`. Для текстовых
чисел используйте `in >> x`. В выражении `x in values` то же слово
`in` контекстно обозначает проверку вхождения.

## Бэкенды и ограничения

| Возможность | Нативный ELF | C11 |
|---|---|---|
| Основные типы, структуры, методы, массивы, `pack` | Да | Да |
| `Uios`, системные вызовы Linux | Да | Да |
| `Tensor` через `include <tensor.h>` | Нет | Да |

Для Tensor добавьте `-Iinclude -lm` при сборке C. Произвольные C-заголовки,
X11, `float`, `auto`, `Vector`, f-строки и конкатенация `str` не входят
в публичный язык. Полный релизный прогон поддерживается на Linux x86-64.

Переполнение целых, деление на ноль и порядок вычисления аргументов пока
не определены. Работа с указателями не даёт общей гарантии безопасности
памяти. Глубокая рекурсия может исчерпать стек. Полные ограничения - в
[SPEC.md](SPEC.md).

## Проверки

```sh
make check
```

Набор проверяет CLI, синтаксис, диагностику, паритет бэкендов, примеры и
`include`. Сгенерированный C11 собирается с `-Wall -Wextra -Wpedantic -Werror`.

## Документация

- [Руководство PDF](output/pdf/lu-guide-ru.pdf).
- [Спецификация языка](SPEC.md).
- [Системное программирование](docs/SYSTEMS.md).
- [Расширение Visual Studio Code](editors/vscode/README.md).
- [Проверка и выпуск](docs/RELEASE.md).
- [Карта покрытия](tests/conformance/MAP.md).
- [Границы паритета бэкендов](docs/meta/parity.md).

## Устройство

```text
src/main.c       CLI и запуск программы
src/frontend.c   проверка публичного синтаксиса, типов и include
src/lexer.c      лексер внутреннего представления
src/parser.c     построение общего AST
src/semantic.c   дополнительный анализ C-бэкенда
src/x86.c        машинный код и статический ELF
src/codegen.c    генератор C11
include/         Uios и tensor.h
editors/vscode/  подсветка, диагностика и команды VS Code
examples/        поставляемые программы Lu
tests/          проверки языка, CLI, примеров и бэкендов
```

Внутреннее представление не является отдельным публичным диалектом.

## Лицензия

[Apache License 2.0](LICENSE). Авторские уведомления: [NOTICE](NOTICE).
