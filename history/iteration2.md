# Итерация 2 — расширение видов проверки и Strategy

После появления дополнительного требования прямое сравнение заменено выбором алгоритма по типу задания. В итоговой версии метод `Service::createSubmission` выглядит так:

```cpp
Submission Service::createSubmission(int studentId, int taskId, const string& answer) {
    findStudent(studentId);
    const Task& task = findTask(taskId);
    unique_ptr<CheckStrategy> strategy = StrategyFactory::create(task.checkType);
    bool correct = strategy->check(task.referenceAnswer, answer);
    Submission submission{state.nextSubmissionId++, studentId, taskId, answer};
    state.submissions.push_back(submission);
    state.results.push_back(CheckResult{submission.id, correct});
    persist();
    return submission;
}
```

Добавлены общий интерфейс `CheckStrategy`, реализации `ExactStrategy`, `NumericStrategy` и `TextStrategy`, а также `StrategyFactory` для выбора нужной реализации. Общий сценарий отправки сохранился: проверка связей, сравнение, создание отправки и результата, сохранение состояния. Изменился только способ выбора и выполнения сравнения.

Полные реализации находятся в `include/core.hpp` и `src/core.cpp`. Этот фрагмент можно сравнить с `iteration1.md`, чтобы показать рефакторинг после появления дополнительного требования.
