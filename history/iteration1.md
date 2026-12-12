# Итерация 1 — базовая проверка точного совпадения

На первом этапе у задания ещё нет выбора алгоритма. В методе создания отправки ответ сравнивается с эталоном напрямую. Это фрагмент первоначального варианта метода `Service::createSubmission`:

```cpp
Submission Service::createSubmission(int studentId, int taskId, const string& answer) {
    findStudent(studentId);
    const Task& task = findTask(taskId);
    bool correct = task.referenceAnswer == answer;
    Submission submission{state.nextSubmissionId++, studentId, taskId, answer};
    state.submissions.push_back(submission);
    state.results.push_back(CheckResult{submission.id, correct});
    persist();
    return submission;
}
```

На этом этапе поддерживалось только точное сравнение строк. Проверка существования студента и задания, создание отправки, создание результата и сохранение состояния уже выполнялись в одном общем сценарии.
