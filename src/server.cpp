#include "core.hpp"
#include <boost/beast/core.hpp>
#include <boost/beast/http.hpp>
#include <boost/asio.hpp>
#include <iostream>
#include <sstream>
using namespace std;
namespace beast = boost::beast;
namespace http = beast::http;
namespace asio = boost::asio;
using tcp = asio::ip::tcp;
using boost::json::value;
using boost::json::object;

static vector<string> splitPath(const string& path) {
    vector<string> parts;
    string part;
    stringstream stream(path);
    while (getline(stream, part, '/')) if (!part.empty()) parts.push_back(part);
    return parts;
}

static int parseId(const string& text) {
    try {
        size_t used = 0;
        int id = stoi(text, &used);
        if (used != text.size() || id <= 0) throw exception();
        return id;
    } catch (...) {
        throw ApiError(400, "Id must be a positive integer");
    }
}

static value parseBody(const string& body) {
    try {
        value parsed = boost::json::parse(body);
        if (!parsed.is_object()) throw ApiError(400, "JSON body must be an object");
        return parsed;
    } catch (const ApiError&) {
        throw;
    } catch (...) {
        throw ApiError(400, "Invalid JSON body");
    }
}

static string requiredString(const object& body, const string& field) {
    if (!body.contains(field) || !body.at(field).is_string()) throw ApiError(400, field + " is required and must be a string");
    return string(body.at(field).as_string());
}

static int requiredInt(const object& body, const string& field) {
    if (!body.contains(field) || !body.at(field).is_int64()) throw ApiError(400, field + " is required and must be an integer");
    int64_t n = body.at(field).as_int64();
    if (n <= 0 || n > 2147483647) throw ApiError(400, field + " must be a positive integer");
    return static_cast<int>(n);
}

static value arrayJson(const vector<Student>& items) {
    boost::json::array result;
    for (const auto& item : items) result.push_back(studentToJson(item));
    return result;
}

static value tasksJson(const vector<Task>& items) {
    boost::json::array result;
    for (const auto& item : items) result.push_back(taskToJson(item));
    return result;
}

static value submissionsJson(const vector<value>& items) {
    boost::json::array result;
    for (const auto& item : items) result.push_back(item);
    return result;
}

static http::status statusFromCode(int code) {
    if (code == 400) return http::status::bad_request;
    if (code == 404) return http::status::not_found;
    if (code == 409) return http::status::conflict;
    if (code == 405) return http::status::method_not_allowed;
    return http::status::internal_server_error;
}

static http::response<http::string_body> makeResponse(http::status status, const value& body, unsigned version) {
    http::response<http::string_body> response{status, version};
    response.set(http::field::server, "Lab3-Variant4");
    response.set(http::field::content_type, "application/json; charset=utf-8");
    response.keep_alive(false);
    response.body() = boost::json::serialize(body);
    response.prepare_payload();
    return response;
}

static http::response<http::string_body> handleRequest(Service& service, const http::request<http::string_body>& request) {
    unsigned version = request.version();
    try {
        string target(request.target());
        size_t query = target.find('?');
        if (query != string::npos) target.resize(query);
        vector<string> path = splitPath(target);
        string method(request.method_string());
        if (path.empty()) throw ApiError(404, "Route not found");

        if (path[0] == "students") {
            if (path.size() == 1 && method == "GET") return makeResponse(http::status::ok, arrayJson(service.getStudents()), version);
            if (path.size() == 1 && method == "POST") {
                object body = parseBody(request.body()).as_object();
                return makeResponse(http::status::created, studentToJson(service.createStudent(requiredString(body, "name"))), version);
            }
            if (path.size() == 2) {
                int id = parseId(path[1]);
                if (method == "GET") return makeResponse(http::status::ok, studentToJson(service.getStudent(id)), version);
                if (method == "PUT") {
                    object body = parseBody(request.body()).as_object();
                    return makeResponse(http::status::ok, studentToJson(service.updateStudent(id, requiredString(body, "name"))), version);
                }
                if (method == "DELETE") {
                    service.deleteStudent(id);
                    return makeResponse(http::status::ok, object{{"deleted", true}}, version);
                }
            }
            if (path.size() == 3 && path[2] == "submissions" && method == "GET") return makeResponse(http::status::ok, submissionsJson(service.getStudentSubmissions(parseId(path[1]))), version);
        }

        if (path[0] == "tasks") {
            if (path.size() == 1 && method == "GET") return makeResponse(http::status::ok, tasksJson(service.getTasks()), version);
            if (path.size() == 1 && method == "POST") {
                object body = parseBody(request.body()).as_object();
                CheckType type = checkTypeFromString(requiredString(body, "check_type"));
                Task created = service.createTask(requiredString(body, "title"), requiredString(body, "reference_answer"), type);
                return makeResponse(http::status::created, taskToJson(created), version);
            }
            if (path.size() == 2) {
                int id = parseId(path[1]);
                if (method == "GET") return makeResponse(http::status::ok, taskToJson(service.getTask(id)), version);
                if (method == "PUT") {
                    object body = parseBody(request.body()).as_object();
                    Task updated = service.updateTask(id, requiredString(body, "title"), requiredString(body, "reference_answer"), checkTypeFromString(requiredString(body, "check_type")));
                    return makeResponse(http::status::ok, taskToJson(updated), version);
                }
                if (method == "DELETE") {
                    service.deleteTask(id);
                    return makeResponse(http::status::ok, object{{"deleted", true}}, version);
                }
            }
            if (path.size() == 3 && path[2] == "stats" && method == "GET") return makeResponse(http::status::ok, service.getTaskStats(parseId(path[1])), version);
            if (path.size() == 3 && path[2] == "submissions" && method == "GET") return makeResponse(http::status::ok, submissionsJson(service.getTaskSubmissions(parseId(path[1]))), version);
        }

        if (path[0] == "submissions") {
            if (path.size() == 1 && method == "GET") return makeResponse(http::status::ok, submissionsJson(service.getSubmissions()), version);
            if (path.size() == 1 && method == "POST") {
                object body = parseBody(request.body()).as_object();
                Submission created = service.createSubmission(requiredInt(body, "student_id"), requiredInt(body, "task_id"), requiredString(body, "answer"));
                return makeResponse(http::status::created, service.getSubmission(created.id), version);
            }
            if (path.size() == 2 && method == "GET") return makeResponse(http::status::ok, service.getSubmission(parseId(path[1])), version);
        }
        if (path[0] == "students" || path[0] == "tasks" || path[0] == "submissions") throw ApiError(405, "Method or route is not supported");
        throw ApiError(404, "Route not found");
    } catch (const ApiError& error) {
        return makeResponse(statusFromCode(error.status), object{{"error", error.what()}}, version);
    } catch (const exception& error) {
        cerr << "Internal error: " << error.what() << endl;
        return makeResponse(http::status::internal_server_error, object{{"error", "Internal server error"}}, version);
    }
}

static void runSession(tcp::socket socket, Service& service) {
    beast::error_code error;
    beast::flat_buffer buffer;
    http::request<http::string_body> request;
    http::read(socket, buffer, request, error);
    if (!error) {
        auto response = handleRequest(service, request);
        http::write(socket, response, error);
    }
    socket.shutdown(tcp::socket::shutdown_both, error);
}

int main(int argc, char* argv[]) {
    try {
        unsigned short port = 8080;
        string dbPath = "data/database.json";
        if (argc >= 2) port = static_cast<unsigned short>(stoi(argv[1]));
        if (argc >= 3) dbPath = argv[2];
        auto storage = make_shared<JsonStorage>(dbPath);
        Service service(storage);
        asio::io_context context{1};
        tcp::acceptor acceptor{context, {tcp::v4(), port}};
        cout << "Server started at http://127.0.0.1:" << port << endl;
        cout << "Database: " << dbPath << endl;
        for (;;) {
            tcp::socket socket{context};
            acceptor.accept(socket);
            runSession(move(socket), service);
        }
    } catch (const exception& error) {
        cerr << "Startup error: " << error.what() << endl;
        return 1;
    }
}
