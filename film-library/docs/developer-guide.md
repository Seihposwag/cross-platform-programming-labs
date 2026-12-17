# Устройство FilmLibrary

## Сборка

Для проекта нужны компилятор C++17, CMake от 3.16, Qt 6 с Widgets, Sql, Network, Test, драйвер QSQLITE и плагины JPEG, SVG и TLS. Проверенные комплекты приведены в README. В Qt Creator откройте CMakeLists.txt, выберите Desktop и цель FilmLibrary. Для qmake оставлен FilmLibrary.pro. Тесты подключены к сборке CMake.

В Ubuntu 24.04 установите зависимости.

```sh
sudo apt install build-essential cmake ninja-build qt6-base-dev libqt6sql6-sqlite libqt6svg6
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j4
./build/FilmLibrary
```

В Windows откройте терминал комплекта Qt MinGW. Проверьте доступность Ninja, CMake и g++ в PATH. Подставьте каталог своей версии Qt.

```powershell
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=C:/Qt/6.12.1/mingw_64
cmake --build build -j4
./build/FilmLibrary.exe
```

## От формы до базы

| Каталог | Назначение |
|---|---|
| src/core | Film и Catalog проверяют обязательные поля, год и оценку. Старый консольный режим работает с отдельным списком в памяти. |
| src/windows | MainWindow связывает команды с таблицей. Editor собирает данные одной карточки. |
| src/models | FilmFilter отбирает строки QSqlTableModel и возвращает индекс исходной записи. |
| src/storage | Library создаёт таблицу, записывает и удаляет строки, формирует копию и ведёт журнал. |
| src/threads | Transfer открывает собственное соединение с базой в рабочем потоке. |
| src/api | Ghibli получает список мультфильмов по HTTPS. |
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
FILM_ONLINE=1 FILM_SHOTS=1 ./FilmTest
```

В PowerShell задайте переменные командой `$env:FILM_ONLINE='1'` и `$env:FILM_SHOTS='1'`, затем из build выполните `./FilmTest.exe -o report.txt,txt`. Без FILM_ONLINE пропускается только внешний запрос. Тестовый профиль изолирован от данных пользователя.

Для проверки памяти из корня проекта в Linux выполните следующие команды.

```sh
CXXFLAGS=-fsanitize=address cmake -S . -B build/asan -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build/asan --target FilmTest -j4
cd build/asan
QT_QPA_PLATFORM=offscreen ASAN_OPTIONS=detect_leaks=1 ./FilmTest
```

## Выпуск

В Windows скопируйте FilmLibrary.exe в dist/windows и запустите windeployqt --release для этого файла. В Ubuntu поместите исполняемый файл в dist/linux, добавьте библиотеки Qt, плагины XCB, SQLite, SVG, JPEG и TLS. В qt.conf укажите относительный каталог plugins. Сценарий run.sh задаёт путь к библиотекам и запускает приложение. Архивы распространяются через GitHub Releases. Каталоги сборки и двоичные файлы исключены из Git.
