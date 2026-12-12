#ifdef NDEBUG
#undef NDEBUG
#endif
#include "core.hpp"
#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>
using namespace std;

class MemoryStorage : public IStorage {
public:
    DatabaseState state;
    DatabaseState load() override { return state; }
    void save(const DatabaseState& value) override { state = value; }
};

static void testExactStrategy() {
    ExactStrategy strategy;
    assert(strategy.check("Hello", "Hello"));
    assert(!strategy.check("Hello", "hello"));
    assert(!strategy.check("42", "42 "));
}

static void testNumericStrategy() {
    NumericStrategy strategy;
    assert(strategy.check("10", "10.01"));
    assert(!strategy.check("10", "10.02"));
    assert(!strategy.check("10", "wrong"));
    assert(!strategy.check("nan", "nan"));
}

static void testTextStrategy() {
    TextStrategy strategy;
    assert(strategy.check("  HeLLo World  ", "hello world"));
    assert(!strategy.check("Hello", "Hello!"));
}

static void testSubmissionAndStatistics() {
    auto storage = make_shared<MemoryStorage>();
    Service service(storage);
    Student student = service.createStudent("Ivan");
    Task task = service.createTask("Arithmetic", "5", CheckType::Numeric);
    service.createSubmission(student.id, task.id, "5.005");
    service.createSubmission(student.id, task.id, "7");
    boost::json::object stats = service.getTaskStats(task.id).as_object();
    assert(stats.at("total_submissions").as_int64() == 2);
    assert(stats.at("correct_answers").as_int64() == 1);
    assert(service.getTaskSubmissions(task.id).size() == 2);
}

static void testReferenceAndTypeImmutability() {
    auto storage = make_shared<MemoryStorage>();
    Service service(storage);
    Student student = service.createStudent("Anna");
    Task task = service.createTask("Capital", "Paris", CheckType::Text);
    service.createSubmission(student.id, task.id, " paris ");
    bool referenceBlocked = false;
    try { service.updateTask(task.id, "Capital", "London", CheckType::Text); }
    catch (const ApiError& error) { referenceBlocked = error.status == 409; }
    assert(referenceBlocked);
    bool typeBlocked = false;
    try { service.updateTask(task.id, "Capital", "Paris", CheckType::Exact); }
    catch (const ApiError& error) { typeBlocked = error.status == 409; }
    assert(typeBlocked);
}

static void testDeleteReferencedObjects() {
    auto storage = make_shared<MemoryStorage>();
    Service service(storage);
    Student student = service.createStudent("Petr");
    Task task = service.createTask("Question", "A", CheckType::Exact);
    service.createSubmission(student.id, task.id, "A");
    bool studentBlocked = false;
    try { service.deleteStudent(student.id); }
    catch (const ApiError& error) { studentBlocked = error.status == 409; }
    assert(studentBlocked);
    bool taskBlocked = false;
    try { service.deleteTask(task.id); }
    catch (const ApiError& error) { taskBlocked = error.status == 409; }
    assert(taskBlocked);
}

static void testNumericReferenceValidation() {
    auto storage = make_shared<MemoryStorage>();
    Service service(storage);
    bool rejected = false;
    try { service.createTask("Bad numeric", "not-a-number", CheckType::Numeric); }
    catch (const ApiError& error) { rejected = error.status == 400; }
    assert(rejected);
}


static void testJsonPersistence() {
    string path = "test_database_persistence.json";
    filesystem::remove(path);
    {
        auto storage = make_shared<JsonStorage>(path);
        Service service(storage);
        Student student = service.createStudent("Saved Student");
        Task task = service.createTask("Saved Task", "42", CheckType::Exact);
        service.createSubmission(student.id, task.id, "42");
    }
    {
        auto storage = make_shared<JsonStorage>(path);
        Service service(storage);
        assert(service.getStudents().size() == 1);
        assert(service.getTasks().size() == 1);
        assert(service.getSubmissions().size() == 1);
        assert(service.getSubmission(1).as_object().at("correct").as_bool());
    }
    filesystem::remove(path);
}

int main() {
    testExactStrategy();
    testNumericStrategy();
    testTextStrategy();
    testSubmissionAndStatistics();
    testReferenceAndTypeImmutability();
    testDeleteReferencedObjects();
    testNumericReferenceValidation();
    testJsonPersistence();
    cout << "All 8 tests passed" << endl;
    return 0;
}
