#include "core.hpp"
#include <fstream>
#include <filesystem>
using namespace std;
using boost::json::value;
using boost::json::object;
using boost::json::parse;
using boost::json::serialize;

JsonStorage::JsonStorage(const string& filePath) : path(filePath) {}

DatabaseState JsonStorage::load() {
    DatabaseState state;
    if (!filesystem::exists(path)) return state;
    ifstream input(path);
    if (!input) throw runtime_error("Cannot open database file");
    string content((istreambuf_iterator<char>(input)), istreambuf_iterator<char>());
    if (content.empty()) return state;
    value root = parse(content);
    object& obj = root.as_object();
    if (obj.contains("next_student_id")) state.nextStudentId = obj.at("next_student_id").as_int64();
    if (obj.contains("next_task_id")) state.nextTaskId = obj.at("next_task_id").as_int64();
    if (obj.contains("next_submission_id")) state.nextSubmissionId = obj.at("next_submission_id").as_int64();
    if (obj.contains("students")) {
        for (const value& item : obj.at("students").as_array()) {
            const object& row = item.as_object();
            state.students.push_back({static_cast<int>(row.at("id").as_int64()), string(row.at("name").as_string())});
        }
    }
    if (obj.contains("tasks")) {
        for (const value& item : obj.at("tasks").as_array()) {
            const object& row = item.as_object();
            state.tasks.push_back({static_cast<int>(row.at("id").as_int64()), string(row.at("title").as_string()), string(row.at("reference_answer").as_string()), checkTypeFromString(string(row.at("check_type").as_string()))});
        }
    }
    if (obj.contains("submissions")) {
        for (const value& item : obj.at("submissions").as_array()) {
            const object& row = item.as_object();
            state.submissions.push_back({static_cast<int>(row.at("id").as_int64()), static_cast<int>(row.at("student_id").as_int64()), static_cast<int>(row.at("task_id").as_int64()), string(row.at("answer").as_string())});
        }
    }
    if (obj.contains("results")) {
        for (const value& item : obj.at("results").as_array()) {
            const object& row = item.as_object();
            state.results.push_back({static_cast<int>(row.at("submission_id").as_int64()), row.at("correct").as_bool()});
        }
    }
    return state;
}

void JsonStorage::save(const DatabaseState& state) {
    object root;
    root["next_student_id"] = state.nextStudentId;
    root["next_task_id"] = state.nextTaskId;
    root["next_submission_id"] = state.nextSubmissionId;
    boost::json::array students;
    for (const Student& item : state.students) students.push_back(object{{"id", item.id}, {"name", item.name}});
    root["students"] = move(students);
    boost::json::array tasks;
    for (const Task& item : state.tasks) tasks.push_back(object{{"id", item.id}, {"title", item.title}, {"reference_answer", item.referenceAnswer}, {"check_type", toString(item.checkType)}});
    root["tasks"] = move(tasks);
    boost::json::array submissions;
    for (const Submission& item : state.submissions) submissions.push_back(object{{"id", item.id}, {"student_id", item.studentId}, {"task_id", item.taskId}, {"answer", item.answer}});
    root["submissions"] = move(submissions);
    boost::json::array results;
    for (const CheckResult& item : state.results) results.push_back(object{{"submission_id", item.submissionId}, {"correct", item.correct}});
    root["results"] = move(results);
    filesystem::path filePath(path);
    if (filePath.has_parent_path()) filesystem::create_directories(filePath.parent_path());
    string temporary = path + ".tmp";
    {
        ofstream output(temporary, ios::binary | ios::trunc);
        if (!output) throw runtime_error("Cannot write database file");
        output << serialize(root);
        if (!output) throw runtime_error("Cannot finish writing database file");
    }
    error_code error;
    filesystem::rename(temporary, path, error);
    if (error) {
        filesystem::remove(path, error);
        error.clear();
        filesystem::rename(temporary, path, error);
        if (error) throw runtime_error("Cannot replace database file");
    }
}
