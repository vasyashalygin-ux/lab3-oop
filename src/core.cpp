#include "core.hpp"
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <cctype>
using namespace std;

ApiError::ApiError(int code, const string& message) : runtime_error(message), status(code) {}

string toString(CheckType type) {
    if (type == CheckType::Exact) return "exact";
    if (type == CheckType::Numeric) return "numeric";
    return "text";
}

CheckType checkTypeFromString(const string& value) {
    if (value == "exact") return CheckType::Exact;
    if (value == "numeric") return CheckType::Numeric;
    if (value == "text") return CheckType::Text;
    throw ApiError(400, "check_type must be exact, numeric or text");
}

static bool parseFiniteNumber(const string& source, double& value) {
    if (source.empty()) return false;
    char* end = nullptr;
    const char* begin = source.c_str();
    value = strtod(begin, &end);
    if (end == begin || !isfinite(value)) return false;
    while (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r') ++end;
    return *end == '\0';
}

static string normalizeText(const string& source) {
    size_t first = 0;
    size_t last = source.size();
    while (first < last && source[first] == ' ') ++first;
    while (last > first && source[last - 1] == ' ') --last;
    string result = source.substr(first, last - first);
    for (char& ch : result) {
        unsigned char c = static_cast<unsigned char>(ch);
        if (c >= 'A' && c <= 'Z') ch = static_cast<char>(c - 'A' + 'a');
    }
    return result;
}

bool ExactStrategy::check(const string& reference, const string& answer) const {
    return reference == answer;
}

bool NumericStrategy::check(const string& reference, const string& answer) const {
    double expected = 0;
    double actual = 0;
    if (!parseFiniteNumber(reference, expected) || !parseFiniteNumber(answer, actual)) return false;
    return fabs(expected - actual) <= 0.01 + 1e-12;
}

bool TextStrategy::check(const string& reference, const string& answer) const {
    return normalizeText(reference) == normalizeText(answer);
}

unique_ptr<CheckStrategy> StrategyFactory::create(CheckType type) {
    if (type == CheckType::Exact) return make_unique<ExactStrategy>();
    if (type == CheckType::Numeric) return make_unique<NumericStrategy>();
    return make_unique<TextStrategy>();
}

boost::json::value studentToJson(const Student& student) {
    return boost::json::object{{"id", student.id}, {"name", student.name}};
}

boost::json::value taskToJson(const Task& task) {
    return boost::json::object{{"id", task.id}, {"title", task.title}, {"reference_answer", task.referenceAnswer}, {"check_type", toString(task.checkType)}};
}

boost::json::value submissionToJson(const Submission& submission, const CheckResult& result) {
    return boost::json::object{{"id", submission.id}, {"student_id", submission.studentId}, {"task_id", submission.taskId}, {"answer", submission.answer}, {"correct", result.correct}};
}

Service::Service(shared_ptr<IStorage> storageValue) : storage(move(storageValue)) {
    if (!storage) throw runtime_error("Storage is not configured");
    state = storage->load();
}

void Service::persist() { storage->save(state); }

Student& Service::findStudent(int id) {
    auto it = find_if(state.students.begin(), state.students.end(), [id](const Student& item) { return item.id == id; });
    if (it == state.students.end()) throw ApiError(404, "Student not found");
    return *it;
}

Task& Service::findTask(int id) {
    auto it = find_if(state.tasks.begin(), state.tasks.end(), [id](const Task& item) { return item.id == id; });
    if (it == state.tasks.end()) throw ApiError(404, "Task not found");
    return *it;
}

const Student& Service::findStudent(int id) const {
    auto it = find_if(state.students.begin(), state.students.end(), [id](const Student& item) { return item.id == id; });
    if (it == state.students.end()) throw ApiError(404, "Student not found");
    return *it;
}

const Task& Service::findTask(int id) const {
    auto it = find_if(state.tasks.begin(), state.tasks.end(), [id](const Task& item) { return item.id == id; });
    if (it == state.tasks.end()) throw ApiError(404, "Task not found");
    return *it;
}

bool Service::hasStudentSubmissions(int id) const {
    return any_of(state.submissions.begin(), state.submissions.end(), [id](const Submission& item) { return item.studentId == id; });
}

bool Service::hasTaskSubmissions(int id) const {
    return any_of(state.submissions.begin(), state.submissions.end(), [id](const Submission& item) { return item.taskId == id; });
}

vector<Student> Service::getStudents() const { return state.students; }
Student Service::getStudent(int id) const { return findStudent(id); }

Student Service::createStudent(const string& name) {
    if (name.empty()) throw ApiError(400, "Student name cannot be empty");
    Student item{state.nextStudentId++, name};
    state.students.push_back(item);
    persist();
    return item;
}

Student Service::updateStudent(int id, const string& name) {
    if (name.empty()) throw ApiError(400, "Student name cannot be empty");
    Student& item = findStudent(id);
    item.name = name;
    persist();
    return item;
}

void Service::deleteStudent(int id) {
    findStudent(id);
    if (hasStudentSubmissions(id)) throw ApiError(409, "Student has submissions and cannot be deleted");
    state.students.erase(remove_if(state.students.begin(), state.students.end(), [id](const Student& item) { return item.id == id; }), state.students.end());
    persist();
}

vector<Task> Service::getTasks() const { return state.tasks; }
Task Service::getTask(int id) const { return findTask(id); }

Task Service::createTask(const string& title, const string& referenceAnswer, CheckType type) {
    if (title.empty()) throw ApiError(400, "Task title cannot be empty");
    if (type == CheckType::Numeric) {
        double number = 0;
        if (!parseFiniteNumber(referenceAnswer, number)) throw ApiError(400, "Numeric reference_answer must be a finite number");
    }
    Task item{state.nextTaskId++, title, referenceAnswer, type};
    state.tasks.push_back(item);
    persist();
    return item;
}

Task Service::updateTask(int id, const string& title, const string& referenceAnswer, CheckType type) {
    if (title.empty()) throw ApiError(400, "Task title cannot be empty");
    Task& item = findTask(id);
    bool submitted = hasTaskSubmissions(id);
    if (submitted && referenceAnswer != item.referenceAnswer) throw ApiError(409, "Reference answer cannot be changed after the first submission");
    if (submitted && type != item.checkType) throw ApiError(409, "Check type cannot be changed after the first submission");
    if (type == CheckType::Numeric) {
        double number = 0;
        if (!parseFiniteNumber(referenceAnswer, number)) throw ApiError(400, "Numeric reference_answer must be a finite number");
    }
    item.title = title;
    item.referenceAnswer = referenceAnswer;
    item.checkType = type;
    persist();
    return item;
}

void Service::deleteTask(int id) {
    findTask(id);
    if (hasTaskSubmissions(id)) throw ApiError(409, "Task has submissions and cannot be deleted");
    state.tasks.erase(remove_if(state.tasks.begin(), state.tasks.end(), [id](const Task& item) { return item.id == id; }), state.tasks.end());
    persist();
}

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

static boost::json::value makeSubmissionJson(const DatabaseState& state, const Submission& submission) {
    auto result = find_if(state.results.begin(), state.results.end(), [&submission](const CheckResult& item) { return item.submissionId == submission.id; });
    if (result == state.results.end()) throw runtime_error("Check result is missing");
    return submissionToJson(submission, *result);
}

vector<boost::json::value> Service::getSubmissions() const {
    vector<boost::json::value> values;
    for (const Submission& item : state.submissions) values.push_back(makeSubmissionJson(state, item));
    return values;
}

boost::json::value Service::getSubmission(int id) const {
    auto it = find_if(state.submissions.begin(), state.submissions.end(), [id](const Submission& item) { return item.id == id; });
    if (it == state.submissions.end()) throw ApiError(404, "Submission not found");
    return makeSubmissionJson(state, *it);
}

vector<boost::json::value> Service::getStudentSubmissions(int studentId) const {
    findStudent(studentId);
    vector<boost::json::value> values;
    for (const Submission& item : state.submissions) if (item.studentId == studentId) values.push_back(makeSubmissionJson(state, item));
    return values;
}

vector<boost::json::value> Service::getTaskSubmissions(int taskId) const {
    findTask(taskId);
    vector<boost::json::value> values;
    for (const Submission& item : state.submissions) if (item.taskId == taskId) values.push_back(makeSubmissionJson(state, item));
    return values;
}

boost::json::value Service::getTaskStats(int taskId) const {
    findTask(taskId);
    int total = 0;
    int correct = 0;
    for (const Submission& item : state.submissions) {
        if (item.taskId != taskId) continue;
        ++total;
        auto result = find_if(state.results.begin(), state.results.end(), [&item](const CheckResult& value) { return value.submissionId == item.id; });
        if (result != state.results.end() && result->correct) ++correct;
    }
    return boost::json::object{{"task_id", taskId}, {"total_submissions", total}, {"correct_answers", correct}};
}
