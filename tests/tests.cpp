#ifdef NDEBUG
#undef NDEBUG
#endif
#include "core.hpp"
#include <cassert>
#include <filesystem>
#include <iostream>
using namespace std;

class MemoryStorage : public IStorage {
public:
    DatabaseState state;
    DatabaseState load() override { return state; }
    void save(const DatabaseState& value) override { state = value; }
};

static void testExactChecking() {
    auto storage = make_shared<MemoryStorage>();
    Service service(storage);
    Student student = service.createStudent("Ivan");
    Task task = service.createTask("Greeting", "Hello", CheckType::Exact);
    service.createSubmission(student.id, task.id, "Hello");
    service.createSubmission(student.id, task.id, "hello");
    auto first = service.getSubmission(1).as_object();
    auto second = service.getSubmission(2).as_object();
    assert(first.at("correct").as_bool());
    assert(!second.at("correct").as_bool());
}

static void testSubmissionAndStatistics() {
    auto storage = make_shared<MemoryStorage>();
    Service service(storage);
    Student student = service.createStudent("Anna");
    Task task = service.createTask("Arithmetic", "5", CheckType::Exact);
    service.createSubmission(student.id, task.id, "5");
    service.createSubmission(student.id, task.id, "7");
    boost::json::object stats = service.getTaskStats(task.id).as_object();
    assert(stats.at("total_submissions").as_int64() == 2);
    assert(stats.at("correct_answers").as_int64() == 1);
    assert(service.getTaskSubmissions(task.id).size() == 2);
}

static void testReferenceImmutability() {
    auto storage = make_shared<MemoryStorage>();
    Service service(storage);
    Student student = service.createStudent("Petr");
    Task task = service.createTask("Capital", "Paris", CheckType::Exact);
    service.createSubmission(student.id, task.id, "Paris");
    bool blocked = false;
    try { service.updateTask(task.id, "Capital", "London", CheckType::Exact); }
    catch (const ApiError& error) { blocked = error.status == 409; }
    assert(blocked);
}

static void testDeleteReferencedObjects() {
    auto storage = make_shared<MemoryStorage>();
    Service service(storage);
    Student student = service.createStudent("Maria");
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
    testExactChecking();
    testSubmissionAndStatistics();
    testReferenceImmutability();
    testDeleteReferencedObjects();
    testJsonPersistence();
    cout << "All 5 iteration 1 tests passed" << endl;
    return 0;
}
