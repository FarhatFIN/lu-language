"""Build the Russian Lu handbook with ReportLab: python3 docs/pdf/build_guide.py."""
from pathlib import Path
from html import escape
from reportlab.pdfgen import canvas
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.platypus import Paragraph, Table, TableStyle
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.colors import HexColor

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / 'output/pdf/lu-guide-ru.pdf'
OUT.parent.mkdir(parents=True, exist_ok=True)
FONTS = Path('/usr/share/fonts/truetype/dejavu')
for name, file in [('Body','DejaVuSans.ttf'),('Bold','DejaVuSans-Bold.ttf'),('Mono','DejaVuSansMono.ttf')]:
    pdfmetrics.registerFont(TTFont(name, str(FONTS / file)))
W,H = 595.28,841.89
INK='#152B38'; MUTED='#57707D'; TEAL='#007F7B'; PAPER='#F8FAF9'
c=canvas.Canvas(str(OUT), pagesize=(W,H))
c.setTitle('Lu | Практическое руководство'); c.setAuthor('Lu Project')
page=0; y=0

def text(value, size=10.5, color=INK, font='Body', width=491):
    global y
    style=ParagraphStyle('p',fontName=font,fontSize=size,leading=size*1.4,textColor=HexColor(color))
    p=Paragraph(escape(value),style); _,h=p.wrap(width,H)
    if y-h<65: raise ValueError(f'Overflow on page {page}')
    p.drawOn(c,52,y-h); y-=h+9

def title(kicker, heading, subtitle):
    global page,y
    if page: c.showPage()
    page+=1
    c.setFillColor(HexColor(PAPER)); c.rect(0,0,W,H,fill=1,stroke=0)
    c.setFillColor(HexColor(TEAL)); c.rect(0,H-12,W,12,fill=1,stroke=0)
    c.setFont('Bold',9); c.drawString(52,H-48,'LU  /  РУКОВОДСТВО РАЗРАБОТЧИКА')
    c.setFillColor(HexColor(MUTED)); c.setFont('Body',8)
    c.drawString(52,35,'Lu   ·   Руководство разработчика')
    c.drawRightString(W-52,35,f'{page:02d}')
    c.setStrokeColor(HexColor('#D8E3E3')); c.line(52,55,W-52,55)
    y=H-96
    text(kicker,9,TEAL,'Bold'); text(heading,27,INK,'Bold'); text(subtitle,11,MUTED)
    c.bookmarkPage(f'p{page}'); c.addOutlineEntry(heading,f'p{page}',level=0)

def h(s): text(s,14,TEAL,'Bold')
def code(s):
    global y
    lines=s.strip('\n').splitlines(); height=len(lines)*12+22
    if y-height<65: raise ValueError(f'Code overflow on {page}')
    c.setFillColor(HexColor('#132D3A')); c.roundRect(52,y-height,491,height,8,fill=1,stroke=0)
    c.setFillColor(HexColor('#E4F5EE')); c.setFont('Mono',8.6)
    for i,line in enumerate(lines):
        if pdfmetrics.stringWidth(line,'Mono',8.6)>465: raise ValueError(f'Long code line: {line}')
        c.drawString(65,y-19-i*12,line)
    y-=height+13

def table(rows, widths=(125,366)):
    global y
    st=ParagraphStyle('cell',fontName='Body',fontSize=9,leading=14,textColor=HexColor(INK))
    cells=[[Paragraph(escape(v),st) for v in row] for row in rows]
    t=Table(cells,colWidths=widths,hAlign='LEFT'); t.setStyle(TableStyle([
        ('BACKGROUND',(0,0),(-1,0),HexColor('#D8EFEB')),
        ('ROWBACKGROUNDS',(0,1),(-1,-1),[HexColor('#FFFFFF'),HexColor('#EDF3F2')]),
        ('VALIGN',(0,0),(-1,-1),'TOP'),('LEFTPADDING',(0,0),(-1,-1),11),
        ('RIGHTPADDING',(0,0),(-1,-1),11),('TOPPADDING',(0,0),(-1,-1),8),('BOTTOMPADDING',(0,0),(-1,-1),8)]))
    _,height=t.wrap(491,H)
    if y-height<65: raise ValueError(f'Table overflow on {page}')
    t.drawOn(c,52,y-height); y-=height+13

title('ЯЗЫК / ИНСТРУМЕНТЫ / ПРАКТИКА','Lu','Системный язык. Явные типы. Два пути к машинному коду.')
y-=20
text('Практическое\nруководство'.replace('\n',' '),34,INK,'Bold')
text('От первой программы до устройства компилятора',16,MUTED)
y-=18
code('include <Uios>\nfn main() int {\n    out << "Hello, Lu!" << endl\n    return 0\n}')
text('Для тех, кто начинает писать на Lu и хочет понимать, что компилятор действительно поддерживает сегодня.',12)
h('ОБ ЭТОМ ИЗДАНИИ')
text('Единый язык Lu не требует заголовка: файл сразу начинается с объявления или include. Руководство описывает публичный синтаксис, нативную сборку и C-бэкенд.')
text('Основа руководства - исходники компилятора и SPEC.md. Подробные правила и известные ограничения закреплены в спецификации и исполняемых тестах.',9,MUTED)

title('НАВИГАЦИЯ','Карта руководства','Читайте последовательно или начните с нужной задачи.')
table([('Страница','Раздел'),('03','Быстрый старт: сборка, запуск, два бэкенда'),('04','Типы, переменные и правила выражений'),('05','Функции, условия и циклы'),('06','Структуры, методы и память'),('07','Ввод-вывод и включаемые файлы'),('08','Битовые поля pack и границы совместимости'),('09','Системный профиль: ELF, syscall и ручная память'),('10','Архитектура и проверка компилятора'),('11','Командная строка, диагностика и источники')])
h('Что такое Lu')
text('Lu - компилируемый язык со статическими типами и компилятором на C. Нативный бэкенд самостоятельно создаёт статический ELF для Linux x86-64. C-бэкенд выдаёт C11, который затем собирается внешним компилятором.')
h('Один язык Lu')
text('Каждый исходный файл и каждая библиотека используют один и тот же синтаксис без маркера Lu. Компилятор проверяет их одним фронтендом; альтернативных диалектов нет.')
text('Публичное имя языка - Lu. В справке, документации и названиях каталогов нет обозначений поколений или номеров продукта.',10,TEAL)

title('01 / СТАРТ','Первая программа','Команды ниже выполняются из корня lu-language на Linux x86-64.')
h('1. Соберите компилятор')
code('make -C src\n./src/luc -h')
text('Нужны GNU Make и компилятор C11; в README указан GCC 9 или новее. После сборки нативной программе не нужны GCC, ассемблер или отдельный линкер.')
h('2. Сохраните hello.lu')
code('include <Uios>\nfn main() int {\n    out << "Hello, Lu!" << endl\n    return 0\n}')
h('3. Скомпилируйте и запустите')
code('./src/luc -n hello.lu -o /tmp/lu-hello\n/tmp/lu-hello\n# Hello, Lu!')
text('Короткий запуск: ./src/luc hello.lu make. Компилятор создаёт временный нативный бинарник, запускает его и возвращает код завершения программы. Без -o временный файл удаляется.')
h('Альтернатива: C11')
code('./src/luc -c hello.lu -o /tmp/lu-hello.c\ngcc -O2 -std=c11 /tmp/lu-hello.c -lm -o /tmp/lu-hello-c\n/tmp/lu-hello-c')

title('02 / ОСНОВЫ','Типы и объявления','Намерение видно в коде: тип обязателен, изменение записывается явно.')
table([('Тип','Значение на Linux x86-64'),('byte / bool','1 байт; byte: 0..255, bool: true или false'),('int / int64','Знаковые целые: 4 / 8 байт'),('str','Указатель на неизменяемые NUL-терминированные байты'),('ptr/T / T[N]','Указатель на T / массив фиксированной длины'),('void','Отсутствие результата функции')])
code('include <Uios>\nfn main() int {\n    vid limit: int = 3\n    var count: int = 0\n    set count = count + limit\n    vid letter: byte = byte(65)\n    out << count << " " << int(letter) << endl\n    return 0\n}')
text('vid запрещает переприсваивание, var разрешает его через set. Без инициализатора объявление получает нулевое значение типа. На верхнем уровне допустимы только неизменяемые глобальные vid.')
h('Правила, которые стоит запомнить')
text('Неявных числовых преобразований нет: пишите int(b) или byte(n). Затенение имён запрещено. Идентификаторы используют ASCII; строки и комментарии могут содержать кириллицу. Проверки кодировки UTF-8 компилятор не выполняет.')
text('В Lu нет float, auto, Vector, null, f-строк и конкатенации str через +. Условия требуют bool. Порядок вычисления аргументов, переполнение целых и деление на ноль спецификацией пока не определены.',9.5,MUTED)

title('03 / УПРАВЛЕНИЕ','Функции и поток исполнения','Код выполняется внутри функций; точка входа - main.')
code('include <Uios>\nfn label(n: int) str {\n    match n {\n        case 0 { return "zero" }\n        else { return "other" }\n    }\n}\n\nfn main() int {\n    var total: int = 0\n    for i in 0..5 {\n        set total = total + i\n    }\n    if total == 10 {\n        out << label(0) << " " << total << endl\n    } else {\n        out << "unexpected" << endl\n    }\n    return 0\n}')
table([('Конструкция','Поведение'),('while condition','Проверяет bool перед каждой итерацией'),('loop N','Повторяет блок N раз'),('for i in a..b','Полуинтервал: a включается, b исключается'),('for x in arr','Перебирает элементы массива'),('break / continue','Выходит из цикла / начинает следующую итерацию')])
text('У функции не более шести параметров; перегрузки и аргументы по умолчанию отсутствуют. return обязателен на всех путях non-void функций. Возврат внутри цикла этого не гарантирует: цикл может не выполниться. Для match по числам и строкам нужна ветка else.',9.5)

title('04 / ДАННЫЕ','Структуры и память','Структуры объединяют поля и методы; self передаётся явно.')
code('include <Uios>\nstruct Counter {\n    value: int\n\n    fn add(self, step: int) int {\n        set self.value = self.value + step\n        return self.value\n    }\n}\n\nfn main() int {\n    var counter: Counter\n    out << counter.add(5) << endl\n    var bytes: ptr/byte = Alloc(64)\n    Memset(bytes, 0, 64)\n    Del bytes\n    return 0\n}')
h('Видимость и копирование')
text('Поля закрыты по умолчанию; pub разрешает доступ снаружи структуры. Методы видимы снаружи. Наследования и неявного this нет. Присваивание структуры или массива копирует значение.')
h('Размеры имеют значение')
text('Alloc(n) выделяет n элементов целевого типа указателя. Memset(p, value, n) и Memcpy(dst, src, n) работают с байтами. Для ptr/byte эти количества совпадают; для других типов различайте число элементов и число байтов.')
text('Del освобождает память. Повторный Del и использование того же имени после Del в той же области видимости отклоняются компилятором. Эта проверка не является общей гарантией безопасности памяти при работе с указателями и их псевдонимами.',9.5,MUTED)

title('05 / БИБЛИОТЕКИ','Потоки и модули','Uios поддерживает текстовый и бинарный ввод.')
code('include <Uios>\n\nfn main() int {\n    var age: int = 0\n    out << "Age: "\n    in >> age\n    out << "Value: " << age << endl\n    return 0\n}')
text('out пишет в stdout, err - в stderr, in читает stdin. Операторы << и >> преобразуются в вызовы типизированных методов. Справа от >> должна находиться переменная. endl - строка перевода строки; вывод небуферизован.')
h('Простой вывод без подключения')
text('Подключите include <Uios> и указывайте разделители явно. Например, out << a << " " << b << endl выводит два значения через пробел. in.read_int_raw(&x) читает до четырёх байтов в int.')
h('Как работает include')
text('include <name> или include "name" включает исходник Lu; при необходимости добавляется .lu. Поиск: каталог включающего файла, рабочий каталог, ./include, ../include, include рядом с luc и уровнем выше, затем каталоги LU_INCLUDE через двоеточие.')
text('Один канонический путь подключается один раз: ромбы и циклы не порождают бесконечной сборки. Включаемые библиотеки, как и главный файл, не имеют заголовка. Отсутствующий файл вызывает ошибку. Пространство std/ - совместимый no-op, не набор загружаемых модулей.')
text('tensor.h - специальное исключение для C-бэкенда. Произвольные C-заголовки, общий FFI и X11 не входят в публичный язык.',10,TEAL)

title('06 / СОВМЕСТИМОСТЬ','pack и границы языка','Управляйте битовыми полями и выбирайте подходящий бэкенд.')
code('include <Uios>\npack byte Flags {\n    vid0..1 lit: bool = false\n    vid2..3 mode: byte = 0\n    vid4..7 code: byte = 0\n}\n\nfn main() int {\n    var flags: Flags\n    set flags.lit = true\n    set flags.mode = 3\n    set flags.code = 9\n    out << int(flags.mode) << " " << int(flags.code) << endl\n    return 0\n}')
text('pack задаёт размещение битовых полей в единице хранения. В записи vid2..3 число после vid - начальный бит, число после .. - конечный. Пример соответствует регрессии tests/language/good/05_pack.lu.')
table([('Возможность','Где использовать'),('Ядро Lu и Uios','Нативный ELF и C11'),('Tensor / tensor.h','Только C-бэкенд; нужен include и -lm'),('X11 и общий C FFI','Не поддерживаются публичным языком')])
h('Практика работы с pack')
text('Держите описание битовых полей рядом с их назначением. Проверяйте диапазоны и не допускайте пересечений. Для внешнего бинарного формата отдельно проверяйте размер единицы хранения и порядок байтов; соглашение внешнего протокола не следует из имён полей.',9.5)

title('07 / СИСТЕМНЫЙ ПРОФИЛЬ','Без libc','Статический Linux x86-64 ELF с прямыми системными вызовами.')
code('fn write(data: ptr/byte, n: int) bool {\n    var rc: int64 = syscall(1, 1, data, n)\n    return rc == int64(n)\n}\n\nfn main() int {\n    var msg: byte[3]\n    set msg[0] = byte(79)\n    set msg[1] = byte(75)\n    set msg[2] = byte(10)\n    if !write(&msg[0], 3) { return 1 }\n    return 0\n}')
h('Сборка')
code('./src/luc -n examples/system.lu -o /tmp/lu-system\nreadelf -l -d /tmp/lu-system\n/tmp/lu-system')
text('Нативный бэкенд сам записывает ELF без динамического загрузчика. readelf не должен показывать INTERP и NEEDED. syscall следует Linux x86-64 ABI и принимает до шести аргументов.')
h('Что нужно контролировать')
text('Проверяйте границы массивов, отрицательные результаты syscall и парность Alloc/Del. Lu не даёт общей гарантии безопасности памяти, atomics, volatile, inline assembly, общего C FFI или модели потоков.',9.5,MUTED)
text('Полный контракт и границы: docs/SYSTEMS.md.',10,TEAL)

title('08 / УСТРОЙСТВО','Как устроен luc','Единый фронтенд проверяет Lu до общего лексера и построения AST.')
code('Lu source + include\n        |\n        v\nfrontend.c: parse, check, lower to internal text\n        |\n        v\nlexer.c -> parser.c -> shared AST\n        |                       |\n        v                       v\nx86.c                     semantic.c\nstatic Linux ELF                |\n                                v\n                           codegen.c -> C11 -> cc')
text('main.c выбирает бэкенд, путь результата и режим запуска. Все исходники проходят frontend.c: здесь работают include и проверки типов. semantic.c выполняет дополнительный анализ перед генерацией C. Внутренний парсер не является отдельным публичным диалектом.')
h('Проверки из корня репозитория')
code('make\nmake check\nmake -C src test-language\nmake -C src test-native')
text('make check включает проверки CLI, паритет бэкендов, положительные и отрицательные программы, эталонный вывод примеров и включаемые файлы. Совпадение двух бэкендов не заменяет эталон: оба могут ошибиться одинаково.')
h('Проверки ошибок')
text('Каждая отрицательная программа проверяется обоими бэкендами. Компилятор должен вернуть код 1, выдать ожидаемое сообщение и не создать результат. Ошибочный исходник не может обойти проверки через другой диалект.',9.5)

title('09 / СПРАВОЧНИК','Команды и диагностика','Компактная памятка для повседневной работы.')
table([('Ключ','Назначение'),('-n / -c','Статический ELF / исходный код C11'),('-o path','Путь результата; без явного бэкенда суффикс .c выбирает C'),('-t / -a','Вывести токены / AST и завершиться; после внутреннего lowering'),('-s / -h','Статистика / справка'),('-d','Отладочный режим; доступность эффекта зависит от бэкенда'),('-O0 ... -O3','Для C записывает уровень в комментарий; оптимизацию задайте также внешнему gcc')])
h('Как читать ошибки')
text('Диагностика Lu имеет вид file:line: error: message. При condition must be bool замените числовое условие явным сравнением. При missing type добавьте : T. При cannot assign to immutable используйте var, если значение действительно должно меняться.')
text('При missing return обеспечьте return на каждом пути, включая else и выход после цикла. При ошибке tensor.h needs the C backend выберите -c и собирайте с -Iinclude -lm. Произвольные C-заголовки не принимаются.')
h('Первоисточники внутри проекта')
text('SPEC.md - нормативные правила и открытые вопросы; src/main.c - фактический CLI; src/Makefile - сборка и проверки; tests/language/good/ и tests/language/bad/ - исполняемые примеры и диагностика.',9)
text('docs/SYSTEMS.md - системный профиль; docs/meta/parity.md - границы паритета; docs/RELEASE.md - релизные проверки; include/Uios.lu - потоки; README.md - обзор. При расхождении обзорного текста и спецификации проверяйте SPEC.md и тесты.',9)
text('Lu Compiler · Apache License 2.0. Лицензия и уведомления об авторстве: LICENSE и NOTICE в корне репозитория.',9,MUTED)
c.save()
print(OUT)
