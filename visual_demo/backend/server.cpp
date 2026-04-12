#define WIN32_LEAN_AND_MEAN
#include "httplib.h"
#include "json.hpp"
#include "../../pure_impl/soft_heap_clean.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <ctime>

using json = nlohmann::json;
using namespace soft_heap_clean;

// ============================================================
// Operation Log
// ============================================================
struct LogEntry {
    std::string timestamp;
    std::string heap_id; // "heap1", "heap2", "system"
    std::string action;  // "insert", "extract", "merge", "reset"
    std::string detail;
};

std::vector<LogEntry> op_log;

std::string now_timestamp() {
    time_t t = time(nullptr);
    struct tm lt;
    localtime_s(&lt, &t);
    char buf[32];
    strftime(buf, sizeof(buf), "%H:%M:%S", &lt);
    return std::string(buf);
}

void log_op(const std::string& heap, const std::string& action, const std::string& detail) {
    op_log.push_back({now_timestamp(), heap, action, detail});
    // Keep last 50 entries
    if (op_log.size() > 50) {
        op_log.erase(op_log.begin());
    }
}

// ============================================================
// Serialization
// ============================================================
json serialize_elements(Element* first) {
    json arr = json::array();
    Element* curr = first;
    while(curr) {
        arr.push_back({{"key", curr->key}, {"vertex", curr->vertex}});
        curr = curr->next;
    }
    return arr;
}

json serialize_node(Node* n) {
    if (!n) return nullptr;
    json j;
    j["rank"] = n->rank;
    j["item"] = nullptr;
    if (n->item) {
        j["item"] = {
            {"common_key", n->item->common_key},
            {"elements", serialize_elements(n->item->first)}
        };
    }
    j["left"] = serialize_node(n->left);
    j["right"] = serialize_node(n->right);
    return j;
}

json serialize_heap(SoftHeap& sh, const std::string& name) {
    json j;
    j["name"] = name;
    j["r"] = sh.get_r();
    j["size"] = sh.size();
    j["heads"] = json::array();
    
    Head* head = sh.get_head();
    if (head && head->next != head) {
        Head* curr = head->next;
        int index = 0;
        while(curr != head && curr != nullptr) {
            json h_json;
            h_json["rank"] = curr->rank;
            if(curr->suffix_min && curr->suffix_min->root && curr->suffix_min->root->item) {
                h_json["suffix_min_key"] = curr->suffix_min->root->item->common_key;
            } else {
                h_json["suffix_min_key"] = nullptr;
            }
            h_json["root"] = serialize_node(curr->root);
            h_json["index"] = index++;
            j["heads"].push_back(h_json);
            curr = curr->next;
        }
    }
    return j;
}

json serialize_log() {
    json arr = json::array();
    for (auto& e : op_log) {
        arr.push_back({
            {"time", e.timestamp},
            {"heap", e.heap_id},
            {"action", e.action},
            {"detail", e.detail}
        });
    }
    return arr;
}

// ============================================================
// Main Server
// ============================================================
int main() {
    httplib::Server svr;

    // Two heaps with default epsilon
    double current_epsilon = 0.5;
    SoftHeap* heap1 = new SoftHeap(current_epsilon);
    SoftHeap* heap2 = new SoftHeap(current_epsilon);

    log_op("system", "init", "Server started with epsilon=" + std::to_string(current_epsilon));

    auto set_cors = [](httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
    };

    auto build_full_state = [&]() -> json {
        json state;
        state["heap1"] = serialize_heap(*heap1, "Primary Heap");
        state["heap2"] = serialize_heap(*heap2, "Secondary Heap");
        state["epsilon"] = current_epsilon;
        state["log"] = serialize_log();
        return state;
    };

    svr.Options(R"(.*)", [&](const httplib::Request&, httplib::Response& res) {
        set_cors(res);
    });

    // Full state of both heaps + log
    svr.Get("/api/state", [&](const httplib::Request&, httplib::Response& res) {
        set_cors(res);
        res.set_content(build_full_state().dump(), "application/json");
    });

    // Insert into heap1 or heap2
    svr.Post("/api/insert", [&](const httplib::Request& req, httplib::Response& res) {
        set_cors(res);
        try {
            auto body = json::parse(req.body);
            int key = body.value("key", 0);
            int vertex = body.value("vertex", 0);
            int heap_id = body.value("heap", 1);

            SoftHeap* target = (heap_id == 2) ? heap2 : heap1;
            std::string hname = (heap_id == 2) ? "heap2" : "heap1";

            target->insert(key, vertex);
            log_op(hname, "insert", "key=" + std::to_string(key) + " vertex=" + std::to_string(vertex));

            res.set_content(build_full_state().dump(), "application/json");
        } catch (...) {
            res.status = 400;
            res.set_content("{\"error\": \"Invalid request body\"}", "application/json");
        }
    });

    // Extract min from heap1 or heap2
    svr.Post("/api/extract", [&](const httplib::Request& req, httplib::Response& res) {
        set_cors(res);
        try {
            int heap_id = 1;
            if (!req.body.empty()) {
                auto body = json::parse(req.body);
                heap_id = body.value("heap", 1);
            }

            SoftHeap* target = (heap_id == 2) ? heap2 : heap1;
            std::string hname = (heap_id == 2) ? "heap2" : "heap1";

            if (!target->empty()) {
                Element ext = target->extract_min();
                log_op(hname, "extract", "extracted key=" + std::to_string(ext.key) + " vertex=" + std::to_string(ext.vertex));

                json state = build_full_state();
                state["last_extracted"] = {{"key", ext.key}, {"vertex", ext.vertex}};
                res.set_content(state.dump(), "application/json");
            } else {
                res.status = 400;
                res.set_content("{\"error\": \"Heap is empty\"}", "application/json");
            }
        } catch (...) {
            res.status = 400;
        }
    });

    // Merge heap2 into heap1
    svr.Post("/api/merge", [&](const httplib::Request&, httplib::Response& res) {
        set_cors(res);
        if (heap2->empty()) {
            res.status = 400;
            res.set_content("{\"error\": \"Secondary heap is empty, nothing to merge\"}", "application/json");
            return;
        }
        int h2_size = heap2->size();
        heap1->merge(*heap2);
        log_op("system", "merge", "Merged " + std::to_string(h2_size) + " elements from Heap2 into Heap1");
        res.set_content(build_full_state().dump(), "application/json");
    });

    // Reset: destroy heaps and recreate with new epsilon
    svr.Post("/api/reset", [&](const httplib::Request& req, httplib::Response& res) {
        set_cors(res);
        try {
            double new_eps = current_epsilon;
            if (!req.body.empty()) {
                auto body = json::parse(req.body);
                new_eps = body.value("epsilon", current_epsilon);
            }
            delete heap1;
            delete heap2;
            current_epsilon = new_eps;
            heap1 = new SoftHeap(current_epsilon);
            heap2 = new SoftHeap(current_epsilon);
            op_log.clear();
            log_op("system", "reset", "Heaps reset with epsilon=" + std::to_string(current_epsilon));
            res.set_content(build_full_state().dump(), "application/json");
        } catch (...) {
            res.status = 400;
        }
    });

    std::cout << "=== Soft Heap Viz Server ===\n";
    std::cout << "Listening on http://localhost:8080\n";
    std::cout << "Epsilon: " << current_epsilon << "\n";
    svr.listen("0.0.0.0", 8080);

    delete heap1;
    delete heap2;
    return 0;
}
