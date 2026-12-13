# Проверки CPPBank

Запускайте команды из папки CPPBank. В Qt Creator можно включить BUILD_TESTING в параметрах CMake и собрать цель bank_tests. Для обычной сборки приложения тесты по умолчанию выключены.

## Запуск в терминале на macOS

Нужны Qt 6 с модулем Test, CMake, pkg-config и libsodium. Если Qt установлен в другом месте, укажите свой путь.

```sh
cmake -S . -B build/tests -DBUILD_TESTING=ON -DCMAKE_PREFIX_PATH="$HOME/Qt/6.12.1/macos"
cmake --build build/tests --target bank_tests
ctest --test-dir build/tests -V
```

CTest запускает один файл с двумя наборами Qt Test. В журнале у каждого набора своя строка Totals. В неё входят две служебные проверки initTestCase и cleanupTestCase. Каждый вариант суммы считается отдельным сценарием.

| Файл | Что проверяем |
| --- | --- |
| bank_tests.cpp | Вход, блокировка, остаток, раздельная история двух счетов |
| database_tests.cpp | Откат при ошибке записи, одновременное чтение, повреждённые записи |
| admin_tests.cpp | Создание клиента, выбор карты, смена PIN, разблокировка |
| window_tests.cpp | Действия через окно, ошибки ввода, открытие старой или повреждённой базы |

Каждый сценарий с базой получает отдельный файл SQLite. Главное окно использует тестовый каталог Qt с уникальным именем приложения. Окна запускаются через offscreen. Этот режим позволяет проверить действия кнопок, но внешний вид нужно оценивать отдельно.

## Покрытие с Apple Clang

```sh
cmake -S . -B build/coverage -DBUILD_TESTING=ON -DCMAKE_BUILD_TYPE=Debug -DCMAKE_PREFIX_PATH="$HOME/Qt/6.12.1/macos" -DCMAKE_CXX_FLAGS="-fprofile-instr-generate -fcoverage-mapping"
cmake --build build/coverage --target bank_tests
ctest --test-dir build/coverage --output-on-failure
xcrun llvm-profdata merge -sparse build/coverage/default.profraw -o build/coverage/bank.profdata
xcrun llvm-cov report build/coverage/bank_tests -instr-profile=build/coverage/bank.profdata atm.cpp bankaccount.cpp database.cpp mainwindow.cpp admindialog.cpp pintohash.cpp transaction.cpp deposittransaction.cpp withdrawtransaction.cpp
```

Для уже настроенной папки build/coverage начинайте со сборки. Отчёт охватывает девять файлов реализации. Точка входа main.cpp заменена тестовой, заголовки и сгенерированный код Qt в подсчёт не включены.
