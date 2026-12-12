# Git: переключение между двумя версиями

В репозитории есть две реальные ветки. Переключение меняет файлы проекта в той же рабочей папке.

## Ветки

- `iteration-1` — базовая версия: точное сравнение строк, CRUD, отправки, результаты, статистика и JSON-хранение.
- `iteration-2` — итоговая версия: Strategy, числовая проверка с точностью 0.01 и текстовая проверка без учёта регистра ASCII и крайних ASCII-пробелов.
- `main` — итоговая версия.

## Как переключаться

```bash
git branch
git switch iteration-1
git switch iteration-2
git switch main
```

Команды показывают ветки и переключают исходники в текущей папке. Перед переключением проверьте `git status` и сохраните незакоммиченные изменения.

## История и сравнение

```bash
git log --oneline --graph --decorate --all
git diff iteration-1..iteration-2
git diff iteration-1..iteration-2 -- include/core.hpp src/core.cpp tests/tests.cpp
git show iteration-1:src/core.cpp
git show iteration-2:src/core.cpp
```

## Публикация

```bash
git remote add origin https://github.com/YOUR_USERNAME/lab3-variant4.git
git push -u origin main iteration-1 iteration-2
```

Замените `YOUR_USERNAME` на свой логин. После публикации переключение веток доступно на странице GitHub в меню Branches.

## Автор коммитов

Исторические локальные коммиты подготовлены от нейтрального автора Student <student@example.com>. Для будущих коммитов задайте свои данные:

```bash
git config user.name "Your Name"
git config user.email "your-email@example.com"
```

Старые коммиты сохраняют записанного автора; менять их следует только если это отдельно требуется.
