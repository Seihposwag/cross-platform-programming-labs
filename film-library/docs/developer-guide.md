# Устройство HalaKittyFilms

## Сборка

Для проекта нужны компилятор C++17, CMake от 3.16, Qt 6 с Widgets, Sql, Network, Test, драйвер QSQLITE и плагины JPEG, SVG и TLS. Проверенные комплекты приведены в README. В Qt Creator откройте CMakeLists.txt, выберите Desktop и цель HalaKittyFilms. Для qmake оставлен FilmLibrary.pro. Тесты подключены к сборке CMake.

В Ubuntu 24.04 установите зависимости.

```sh
sudo apt install build-essential cmake ninja-build qt6-base-dev libqt6sql6-sqlite libqt6svg6
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
./build/HalaKittyFilms
```

В Windows откройте терминал комплекта Qt MinGW. Проверьте доступность Ninja, CMake и g++ в PATH. Подставьте каталог своей версии Qt.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/6.12.1/mingw_64
cmake --build build -j4
./build/HalaKittyFilms.exe
```

## От формы до базы

| Каталог | Назначение |
|---|---|
| src/core | Film и Catalog проверяют обязательные поля, год и оценку. Старый консольный режим работает с отдельным списком в памяти. |
| src/windows | MainWindow связывает команды с таблицей. Editor собирает данные одной карточки. |
| src/models | FilmFilter отбирает строки QSqlTableModel и возвращает индекс исходной записи. |
| src/storage | Library создаёт таблицу, записывает и удаляет строки, формирует копию и ведёт журнал. |
| src/threads | Transfer открывает собственное соединение с базой в рабочем потоке. |
| src/api | Kinopoisk выполняет поиск по названию и загружает постер отдельным запросом. |
| src/network | Exchange отправляет JSON по TCP на localhost. |
| src/widgets | Chart рисует распределение жанров через QPainter. |
| resources | В resources.qrc подключены значки, обложка, общий стиль и заготовка перевода. |
| tests | Тесты QTest и начальные данные. |
| docs | Инструкции, форма выбора темы и снимки интерфейса. |

Первичный ключ таблицы films хранится в поле id. Название, жанр, статус, описание и постер имеют тип TEXT, год INTEGER, оценка REAL. Изображение кодируется в Base64. При выборе файла форма уменьшает его до размера в пределах 600 × 900 пикселей и сохраняет в JPEG.

При изменении фильма MainWindow получает исходную строку через mapToSource. Поэтому после сортировки сохраняется выбранный фильм. При импорте Library записывает строки в одной транзакции. При ошибке выполняется rollback. Отдельное соединение в режиме WAL позволяет продолжать чтение. В конце интерфейс перечитывает модель. Для очень больших коллекций ограничением остаются объём памяти под JSON и финальная загрузка всех строк для поиска.

## Воспроизведение проверок

```sh
ctest --test-dir build --output-on-failure
cd build
FILM_SHOTS=1 ./FilmTest
```

В PowerShell задайте переменную `$env:FILM_SHOTS=1` и выполните `./FilmTest.exe -o report.txt,txt` из каталога сборки. Тест использует отдельный профиль. Проверка API выполняется на локальном JSON. Настоящий ключ не нужен.

Для проверки памяти из корня проекта в Linux выполните следующие команды.

```sh
CXXFLAGS=-fsanitize=address cmake -S . -B build/asan -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build/asan --target FilmTest -j4
cd build/asan
QT_QPA_PLATFORM=offscreen ASAN_OPTIONS=detect_leaks=1 ./FilmTest
```

## Сравнение Debug и Release

Для Debug повторите конфигурацию из раздела сборки, заменив каталог build на build-debug и Release на Debug. Затем выполните следующие команды в обеих системах.

```sh
cmake --build build-debug -j4
ctest --test-dir build-debug --output-on-failure
ctest --test-dir build --output-on-failure
```

В обеих конфигурациях проверьте добавление записи, редактирование, отмену удаления, экспорт и восстановление. При ошибке ввода приложение должно сохранить текущую форму. В Debug дополнительно выполняются Q_ASSERT и Q_ASSERT_X. Определение QT_MESSAGELOGCONTEXT сохраняет имя исходного файла и номер строки в выпускной сборке.

Путь к log.txt можно посмотреть в меню «Справка → Диагностика», наведя указатель на кнопку журнала. Обработчик в src/storage/library.cpp использует мьютекс и записывает строки в UTF-8. Внутри него нет повторных вызовов функций логирования Qt.

## Выпуск

Пути для своей машины задайте по [примеру окружения](../packaging/env.example). В Windows откройте терминал комплекта Qt, чтобы windeployqt был доступен в PATH. В Linux сценарий рассчитан на системный Qt из Ubuntu 24.04 x86-64.

| Система | Команда после сборки Release | Результат |
|---|---|---|
| Windows | `cmake --build build --target package_windows` | build/dist/windows |
| Ubuntu | `bash packaging/linux.sh build` | build/dist/linux |

В Windows windeployqt копирует DLL и плагины. В Linux сценарий копирует библиотеки Qt и плагины XCB, TLS, SQLite, JPEG и SVG. Путь к библиотекам задаёт run.sh. Оба комплекта содержат демонстрационный JSON и руководство. Для проверки распакуйте архив отдельно от исходников, откройте диагностику и импортируйте пример. Не включайте в архив личную базу, ключи и журналы.
