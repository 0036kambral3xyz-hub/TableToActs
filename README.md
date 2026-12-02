# TableToActs (v2.x.x)

**TableToActs** is a Windows desktop utility (`.exe`) written in C++, designed to automate the generation of primary accounting documentation when writing off Fixed Assets (FA).

The program parses structured registers from accounting systems and automatically populates document templates, eliminating manual copying of details and minimizing the risk of errors during bulk data processing.

---

## Architecture and Data Processing Pipeline

1. **Input:** A consolidated fixed assets register in `.xlsx` format.
2. **Parsing and Validation:** Reading the file structure, mapping fields (inventory number, item name, initial/book value, accumulated depreciation, financially responsible person [FRP], etc.), and verifying data integrity.
3. **Document Rendering:** Inserting validated data into pre-configured templates.
4. **Output:** Generating individual `.docx` (Microslop Word) files for each fixed asset unit (1 inventory number = a separate document package).

---

## Core Features (v2.x.x)

* **Data Import from 1C:Enterprise 8:** Support for processing `.xlsx` exports. *Note: the base parser requires adapting field mapping to the customer's specific database configuration.*
* **Batch Document Generation (`.docx`):** Automatic creation of two document types for each item in the register:
  * Fixed asset write-off act;
  * Technical and economic justification (TEJ) for write-off.
* **Standalone:** The program is distributed as a `TableToActs.exe` executable and does not require complex server infrastructure deployment.

---

## Benchmarks (Performance)

Testing was conducted on a real sample of **50 fixed asset items**:

| Stage | Manual Process | Using TableToActs |
| :--- | :--- | :--- |
| Data preparation and validation | ~5–6 business days (including formatting) | 1–2 hours (preparing the consolidated table) |
| Output file generation (`.docx`) | — | **< 5 seconds** (100 documents: 50 Acts + 50 TEJs) |

---

## System Requirements and Launch

### Environment Requirements
* **OS:** Windows 10/11 x64

### Quick Start
- Download the latest release from the **Releases** section and extract the archive into your working directory.
- Make sure the program folder contains:
  - Up-to-date template files (`Шаблон-ТЕО.docx` and `Шаблон-АС.docx`).
  - The fixed assets register spreadsheet (`Таблиця.xlsx`).
  - The `ТЕО` and `АС` folders.
- Run `TableToActs.exe`.

---

## Roadmap

* **Integration with A5 System (A5 Solutions):** Implementing a module for direct import of fixed assets registers from the A5 environment (via API or standardized export).
* **Batch Grouping:** Adding logic for automatically sorting and combining items into consolidated document packages by asset type, department, or financially responsible person.
* **External Mapping Configuration:** Moving 1C8 column mapping rules into a configuration file (`appsettings.json`) so the utility can be adapted to new databases without recompiling the `.exe`.

---

# TableToActs (v2.x.x)

**TableToActs** — десктопна утиліта для Windows (`.exe`), написана на C++, призначена для автоматизації генерації первинної облікової документації при списанні Основних Засобів (ОЗ). 

Програма парсить структуровані реєстри облікових систем та автоматично заповнює шаблони документів, усуваючи ручне перенесення реквізитів та мінімізуючи ризик помилок при масовій обробці даних.

---

## Архітектура та пайплайн обробки даних

1. **Вхідні дані (Input):** Зведений реєстр основних засобів у форматі `.xlsx`.
2. **Парсинг та валідація:** Читання структури файлу, мапінг полів (інвентарний номер, найменування, первісна/балансова вартість, сума зносу, МОЛ тощо) та перевірка цілісності реквізитів.
3. **Рендеринг документів:** Підстановка валідованих даних у попередньо налаштовані шаблони.
4. **Вихідні дані (Output):** Генерація окремих файлів у форматі `.docx` (Microsoft Word) для кожної одиниці ОЗ (1 інвентарний номер = окремий пакет документів).

---

## Основний функціонал (v2.x.x)

* **Імпорт даних із 1С:Підприємство 8:** Підтримка обробки вивантажень у форматі `.xlsx`. *Примітка: базовий парсер вимагає адаптації мапінгу полів під конкретну конфігурацію бази даних замовника.*
* **Пакетна генерація документів (`.docx`):** Автоматичне створення двох типів документів для кожного об'єкта з реєстру:
  * Акт на списання основних засобів;
  * Техніко-економічне обґрунтування (ТЕО) списання.
* **Автономність (Standalone):** Програма постачається у вигляді виконуваного файлу `TableToActs.exe` і не потребує складного розгортання серверної інфраструктури.

---

## Бенчмарки (Продуктивність)

Тестування проводилося на реальній вибірці з **50 об'єктів основних засобів**:

| Етап | Ручний процес | З використанням TableToActs |
| :--- | :--- | :--- |
| Підготовка та валідація даних | ~5–6 робочих днів (включно з оформленням) | 1–2 години (підготовка зведеної таблиці) |
| Генерація вихідних файлів (`.docx`) | — | **< 5 секунд** (100 документів: 50 Актів + 50 ТЕО) |

---

## Системні вимоги та запуск

### Вимоги до середовища
* **ОС:** Windows 10/11 x64

### Швидкий старт
- Завантажте актуальний реліз із розділу **Releases** та розпакуйте архів у робочу директорію.
- Переконайтеся, що в папці з програмою наявні:
  - Актульні файли шаблонів (`Шаблон-ТЕО.docx` та `Шаблон-АС.docx`).
  - Файл таблиці з реєстром основних засобів (`Таблиця.xlsx`).
  - Папки `ТЕО` та `АС`.
- Запустіть `TableToActs.exe`.

---

## Roadmap (План розвитку)

* **Інтеграція із системою А5 (A5 Solutions):** Реалізація модуля прямого імпорту реєстрів основних засобів із середовища А5 (через API або стандартизований експорт).
* **Розумне групування (Batch Grouping):** Додавання логіки автоматичного сортування та об'єднання об'єктів у зведені пакети документів за типом активів, підрозділом або матеріально відповідальною особою.
* **Зовнішня конфігурація мапінгу:** Винесення правил зіставлення колонок 1С8 у конфігураційний файл (`appsettings.json`), щоб адаптувати утиліту під нові бази даних без перекомпіляції `.exe`.