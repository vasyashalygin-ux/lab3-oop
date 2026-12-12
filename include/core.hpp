#pragma once
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>
#include <boost/json.hpp>
using namespace std;

class ApiError : public runtime_error {
public:
    int status;
    ApiError(int code, const string& message);
};

enum class CheckType { Exact, Numeric, Text };
string toString(CheckType type);
CheckType checkTypeFromString(const string& value);

struct Student {
    int id;
    string name;
};

struct Task {
    int id;
    string title;
    string referenceAnswer;
    CheckType checkType;
};

struct Submission {
    int id;
    int studentId;
    int taskId;
    string answer;
};

struct CheckResult {
    int submissionId;
    bool correct;
};

struct DatabaseState {
    int nextStudentId = 1;
    int nextTaskId = 1;
    int nextSubmissionId = 1;
    vector<Student> students;
    vector<Task> tasks;
    vector<Submission> submissions;
    vector<CheckResult> results;
};

class IStorage {
public:
    virtual ~IStorage() = default;
    virtual DatabaseState load() = 0;
    virtual void save(const DatabaseState& state) = 0;
};

class JsonStorage : public IStorage {
    string path;
public:
    explicit JsonStorage(const string& filePath);
    DatabaseState load() override;
    void save(const DatabaseState& state) override;
};

class CheckStrategy {
public:
    virtual ~CheckStrategy() = default;
    virtual bool check(const string& reference, const string& answer) const = 0;
};

class ExactStrategy : public CheckStrategy {
public:
    bool check(const string& reference, const string& answer) const override;
};

class NumericStrategy : public CheckStrategy {
public:
    bool check(const string& reference, const string& answer) const override;
};

class TextStrategy : public CheckStrategy {
public:
    bool check(const string& reference, const string& answer) const override;
};

class StrategyFactory {
public:
    static unique_ptr<CheckStrategy> create(CheckType type);
};

class Service {
    DatabaseState state;
    shared_ptr<IStorage> storage;
    void persist();
    Student& findStudent(int id);
    Task& findTask(int id);
    const Student& findStudent(int id) const;
    const Task& findTask(int id) const;
    bool hasStudentSubmissions(int id) const;
    bool hasTaskSubmissions(int id) const;
public:
    explicit Service(shared_ptr<IStorage> storage);
    vector<Student> getStudents() const;
    Student getStudent(int id) const;
    Student createStudent(const string& name);
    Student updateStudent(int id, const string& name);
    void deleteStudent(int id);
    vector<Task> getTasks() const;
    Task getTask(int id) const;
    Task createTask(const string& title, const string& referenceAnswer, CheckType type);
    Task updateTask(int id, const string& title, const string& referenceAnswer, CheckType type);
    void deleteTask(int id);
    Submission createSubmission(int studentId, int taskId, const string& answer);
    vector<boost::json::value> getSubmissions() const;
    boost::json::value getSubmission(int id) const;
    vector<boost::json::value> getStudentSubmissions(int studentId) const;
    vector<boost::json::value> getTaskSubmissions(int taskId) const;
    boost::json::value getTaskStats(int taskId) const;
};

boost::json::value studentToJson(const Student& student);
boost::json::value taskToJson(const Task& task);
boost::json::value submissionToJson(const Submission& submission, const CheckResult& result);
