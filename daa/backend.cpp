#include "httplib.h"
#include "json.hpp"
#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <fstream>
#include <sstream>

using json = nlohmann::json;
using namespace httplib;

// Utility to create a bad request JSON response
void bad_request(Response& res, const std::string& msg, int code = 400) {
    json j;
    j["ok"] = false;
    j["error"] = msg;
    res.status = code;
    res.set_content(j.dump(), "application/json");
}

int main() {
    Server app;

    // Enable CORS
    app.Options(R"(.*)", [](const Request& req, Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
    });

    auto set_cors = [](Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
    };

    app.Post("/solve/knapsack", [&set_cors](const Request& req, Response& res) {
        set_cors(res);
        try {
            auto data = json::parse(req.body);
            if (!data.contains("capacity") || !data.contains("weights") || !data.contains("values")) {
                bad_request(res, "Missing fields.");
                return;
            }

            int capacity = data["capacity"].get<int>();
            if (capacity < 1) {
                bad_request(res, "'capacity' must be a positive integer.");
                return;
            }

            auto weights_j = data["weights"];
            auto values_j = data["values"];

            if (!weights_j.is_array() || !values_j.is_array()) {
                bad_request(res, "'weights' and 'values' must be arrays.");
                return;
            }

            if (weights_j.empty() || values_j.empty()) {
                bad_request(res, "'weights' and 'values' must not be empty.");
                return;
            }

            if (weights_j.size() != values_j.size()) {
                bad_request(res, "'weights' and 'values' must have the same length.");
                return;
            }

            std::vector<int> weights;
            std::vector<int> values;
            for (auto& w : weights_j) weights.push_back(w.get<int>());
            for (auto& v : values_j) values.push_back(v.get<int>());

            int n = weights.size();
            int W = capacity;

            std::vector<std::vector<int>> dp(n + 1, std::vector<int>(W + 1, 0));
            json steps = json::array();

            for (int i = 1; i <= n; i++) {
                int wt = weights[i - 1];
                int val = values[i - 1];
                for (int w = 0; w <= W; w++) {
                    if (wt > w) {
                        dp[i][w] = dp[i - 1][w];
                        json step;
                        step["i"] = i;
                        step["w"] = w;
                        step["value"] = dp[i][w];
                        step["action"] = "skip";
                        step["reason"] = "weight " + std::to_string(wt) + " > capacity " + std::to_string(w);
                        step["item_weight"] = wt;
                        step["item_value"] = val;
                        steps.push_back(step);
                    } else {
                        int exclude = dp[i - 1][w];
                        int include = val + dp[i - 1][w - wt];
                        dp[i][w] = std::max(exclude, include);
                        bool included = include > exclude;
                        json step;
                        step["i"] = i;
                        step["w"] = w;
                        step["value"] = dp[i][w];
                        step["action"] = included ? "include" : "exclude";
                        
                        std::string reason_str;
                        if (included) {
                            reason_str = "include: val(" + std::to_string(val) + ")+dp[" + std::to_string(i - 1) + "][" + std::to_string(w - wt) + "](" + std::to_string(dp[i-1][w-wt]) + ")=" + std::to_string(include) + " > exclude: dp[" + std::to_string(i-1) + "][" + std::to_string(w) + "](" + std::to_string(exclude) + ")";
                        } else {
                            reason_str = "exclude: dp[" + std::to_string(i-1) + "][" + std::to_string(w) + "](" + std::to_string(exclude) + ") >= include: val(" + std::to_string(val) + ")+dp[" + std::to_string(i - 1) + "][" + std::to_string(w - wt) + "](" + std::to_string(dp[i-1][w-wt]) + ")=" + std::to_string(include);
                        }
                        step["reason"] = reason_str;
                        step["item_weight"] = wt;
                        step["item_value"] = val;
                        steps.push_back(step);
                    }
                }
            }

            std::vector<int> selected;
            int w = W;
            for (int i = n; i > 0; i--) {
                if (dp[i][w] != dp[i - 1][w]) {
                    selected.push_back(i);
                    w -= weights[i - 1];
                }
            }
            std::reverse(selected.begin(), selected.end());

            json response;
            response["ok"] = true;
            response["dp_table"] = dp;
            response["max_value"] = dp[n][W];
            response["selected_items"] = selected;
            response["steps"] = steps;
            response["n"] = n;
            response["W"] = W;
            response["weights"] = weights;
            response["values"] = values;

            res.set_content(response.dump(), "application/json");

        } catch (const std::exception& e) {
            bad_request(res, "Invalid JSON body.");
        }
    });

    app.Post("/solve/lcs", [&set_cors](const Request& req, Response& res) {
        set_cors(res);
        try {
            auto data = json::parse(req.body);
            std::string s1 = data.value("s1", "");
            std::string s2 = data.value("s2", "");

            if (s1.empty() || s2.empty()) {
                bad_request(res, "'s1' and 's2' must not be empty.");
                return;
            }

            std::transform(s1.begin(), s1.end(), s1.begin(), ::toupper);
            std::transform(s2.begin(), s2.end(), s2.begin(), ::toupper);

            int m = s1.length();
            int n = s2.length();

            std::<vector<int>> dp(m + 1, std::vector<int>(n + 1, 0));
            json steps = json::array();

            for (int i = 1; i <= m; i++) {
                for (int j = 1; j <= n; j++) {
                    char c1 = s1[i - 1];
                    char c2 = s2[j - 1];
                    if (c1 == c2) {
                        dp[i][j] = dp[i - 1][j - 1] + 1;
                        json step;
                        step["i"] = i;
                        step["j"] = j;
                        step["value"] = dp[i][j];
                        step["match"] = true;
                        step["chars"] = json::array({std::string(1, c1), std::string(1, c2)});
                        step["reason"] = "s1[" + std::to_string(i) + "]='" + std::string(1, c1) + "' == s2[" + std::to_string(j) + "]='" + std::string(1, c2) + "' -> dp[" + std::to_string(i-1) + "][" + std::to_string(j-1) + "]+1=" + std::to_string(dp[i][j]);
                        steps.push_back(step);
                    } else {
                        dp[i][j] = std::max(dp[i - 1][j], dp[i][j - 1]);
                        json step;
                        step["i"] = i;
                        step["j"] = j;
                        step["value"] = dp[i][j];
                        step["match"] = false;
                        step["chars"] = json::array({std::string(1, c1), std::string(1, c2)});
                        step["reason"] = "s1[" + std::to_string(i) + "]='" + std::string(1, c1) + "' != s2[" + std::to_string(j) + "]='" + std::string(1, c2) + "' -> max(dp[" + std::to_string(i-1) + "][" + std::to_string(j) + "]=" + std::to_string(dp[i-1][j]) + ", dp[" + std::to_string(i) + "][" + std::to_string(j-1) + "]=" + std::to_string(dp[i][j-1]) + ")=" + std::to_string(dp[i][j]);
                        steps.push_back(step);
                    }
                }
            }

            json path = json::array();
            std::string lcs_string = "";
            int i = m, j = n;
            while (i > 0 && j > 0) {
                if (s1[i - 1] == s2[j - 1]) {
                    path.push_back({i, j});
                    lcs_string += s1[i - 1];
                    i--;
                    j--;
                } else if (dp[i - 1][j] > dp[i][j - 1]) {
                    i--;
                } else {
                    j--;
                }
            }

            std::reverse(lcs_string.begin(), lcs_string.end());
            std::reverse(path.begin(), path.end());

            json response;
            response["ok"] = true;
            response["dp_table"] = dp;
            response["lcs_length"] = dp[m][n];
            response["lcs_string"] = lcs_string;
            response["path"] = path;
            response["steps"] = steps;
            response["m"] = m;
            response["n"] = n;
            response["s1"] = s1;
            response["s2"] = s2;

            res.set_content(response.dump(), "application/json");

        } catch (const std::exception& e) {
            bad_request(res, "Invalid JSON body.");
        }
    });

    app.Get("/", [](const Request& req, Response& res) {
        std::ifstream file("dp-visualizer.html");
        if (file) {
            std::stringstream buffer;
            buffer << file.rdbuf();
            res.set_content(buffer.str(), "text/html");
        } else {
            res.status = 404;
            res.set_content("File not found", "text/plain");
        }
    });

    app.Get("/health", [&set_cors](const Request& req, Response& res) {
        set_cors(res);
        json response;
        response["status"] = "ok";
        response["message"] = "DP Visualizer API is running (C++ Backend)";
        response["endpoints"] = {
            {"POST /solve/knapsack", "0/1 Knapsack solver"},
            {"POST /solve/lcs", "Longest Common Subsequence solver"}
        };
        res.set_content(response.dump(), "application/json");
    });

    std::cout << "\n🚀  DP Visualizer Backend (C++)\n";
    std::cout << "   Listening on http://localhost:5000\n\n";
    
    app.listen("0.0.0.0", 5000);

    return 0;
}
