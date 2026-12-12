# OneSpace — схема классов

OneSpace — настольное приложение на C++17 и Qt5 Widgets для задач, календаря, привычек и личных финансов.

```mermaid
classDiagram
    direction LR

    class MainWindow
    class CalendarPage
    class PlannerCalendarWidget
    class HabitsPage
    class HabitGridWidget
    class FinancePage

    class ApplicationController
    class AppData
    class DashboardPage
    class TasksPage
    class TaskManager
    class Task
    class CommandParser
    class DataStorage
    class ProductivityChartWidget

    class EventManager {
        +addEvent(event) int
        +updateEvent(event) bool
        +removeEvent(eventId) bool
    }
    class HabitManager {
        +addHabit(habit) int
        +updateHabit(habit) bool
        +removeHabit(habitId) bool
        +setCompleted(habitId, date, completed) bool
    }
    class FinanceManager {
        +addTransaction(transaction) int
        +updateTransaction(transaction) bool
        +removeTransaction(transactionId) bool
        +balanceMinor() qint64
    }

    class Event {
        +int id
        +QString title
        +QDate date
        +QTime time
        +QString description
    }
    class Habit {
        +int id
        +QString title
        +QString description
        +QDate createdAt
        +vector~QDate~ completedDates
    }
    class Transaction {
        +int id
        +TransactionType type
        +qint64 amountMinor
        +QString category
        +QDate date
        +QString comment
    }
    class TransactionType {
        <<enumeration>>
        Income
        Expense
    }

    MainWindow *-- CalendarPage
    MainWindow *-- HabitsPage
    MainWindow *-- FinancePage
    MainWindow *-- DashboardPage
    MainWindow *-- TasksPage
    MainWindow *-- CommandParser
    MainWindow --> ApplicationController
    CalendarPage *-- PlannerCalendarWidget
    CalendarPage --> ApplicationController
    HabitsPage *-- HabitGridWidget
    HabitsPage --> ApplicationController
    FinancePage --> ApplicationController

    ApplicationController ..> EventManager
    ApplicationController ..> HabitManager
    ApplicationController ..> FinanceManager
    ApplicationController ..> TaskManager
    ApplicationController ..> DataStorage
    EventManager --> AppData
    HabitManager --> AppData
    FinanceManager --> AppData
    TaskManager ..> AppData
    AppData *-- "0..*" Event
    AppData *-- "0..*" Habit
    AppData *-- "0..*" Transaction
    AppData *-- "0..*" Task
    Transaction --> TransactionType

    CommandParser ..> TaskManager
    CommandParser ..> FinanceManager
    DataStorage ..> AppData
```

## Сборка и запуск

Нужны компилятор с поддержкой C++17, CMake 3.16 или новее и Qt 5.15
с компонентами Widgets и Test.

На macOS установите инструменты командной строки Xcode, CMake и Qt 5.
Если Qt установлен через Homebrew, из корня проекта выполните:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt@5)"
cmake --build build --parallel
ctest --test-dir build --output-on-failure
open build/OneSpace.app
```

На Debian или Ubuntu установите `build-essential`, `cmake` и `qtbase5-dev`.
Затем выполните:

```sh
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/OneSpace
```

## Как взаимодействуют классы

- `MainWindow` создаёт страницы и переключает их через `QStackedWidget`. Страницы календаря, привычек и финансов обращаются к менеджерам через `ApplicationController`.
- Менеджеры наследуются от `QObject`, меняют коллекции через ссылку на `AppData` и отправляют сигналы об изменениях. Страницы подписываются на эти сигналы и обновляют интерфейс.
- `PlannerCalendarWidget` рисует отметки событий, сроков задач и выполненных привычек. `HabitGridWidget` рисует последние 30 дней и сообщает о нажатии сигналом `dateClicked`. Отметку меняет `HabitManager` по запросу `HabitsPage`.
- `MainWindow` передаёт текст в `CommandParser`. Конструктор парсера получает менеджеры задач и финансов. Финансовые суммы хранятся в копейках в поле `Transaction::amountMinor`.

## Тестовый профиль

На macOS выполните `open -n build/OneSpace.app --args --demo`. На других системах передайте собранному OneSpace параметр `--demo`. При первом запуске профиль получает неделю примеров относительно сегодняшней даты: 14 задач, 12 событий, 5 привычек и 16 операций. Следующие запуски открывают сохранённый профиль. Обычный запуск открывает личные данные.

## Локальный помощник

Для работы с моделью на Mac нужен доступный приложению `python3`, запущенный oMLX и установленная в нём модель `Qwen3-8B-4bit`. Скрипт Python использует стандартную библиотеку. При сборке CMake копирует его рядом с исполняемым файлом. Запустите oMLX на `http://127.0.0.1:8000` и проверьте, что модель доступна серверу. Ключ читается из настроек oMLX в домашней папке или из переменной `ONESP_OMLX_KEY`. Для другого локального порта или имени модели задайте `ONESP_OMLX_URL` или `ONESP_OMLX_MODEL` в окружении процесса.

Введите «Встреча с Егором завтра в 15:30» и проверьте предложенную дату перед сохранением. Запрос «Сколько я потратил за неделю?» использует Python и данные профиля, суммы рассчитываются в копейках. Тесты помощника запускаются из корня проекта командой `python3 -m unittest discover -s ai`.
