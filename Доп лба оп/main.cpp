#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <climits>

using namespace std;


struct Denom {
    int value;
    int count;
};


struct Task {
    vector<Denom> wallet;
    int amount;
    string strategy;
    vector<Denom> dispense;
};




void skipSpaces(const string& s, int& pos) {
    while (pos < (int)s.size() && (s[pos] == ' ' || s[pos] == '\n' || s[pos] == '\r' || s[pos] == '\t')) {
        pos++;
    }
}

bool expect(const string& s, int& pos, char c) {
    skipSpaces(s, pos);
    if (pos < (int)s.size() && s[pos] == c) {
        pos++;
        return true;
    }
    if (pos < (int)s.size()) {
        pos++; 
    }
    return false;
}

string parseString(const string& s, int& pos) {
    skipSpaces(s, pos);
    string result;
    if (pos >= (int)s.size() || s[pos] != '"') {
        if (pos < (int)s.size()) pos++;
        return result;
    }
    pos++; 
    while (pos < (int)s.size() && s[pos] != '"') {
        result += s[pos];
        pos++;
    }
    if (pos < (int)s.size()) {
        pos++; 
    }
    return result;
}

int parseInt(const string& s, int& pos) {
    skipSpaces(s, pos);
    int value = 0;
    bool hasDigits = false;
    while (pos < (int)s.size() && s[pos] >= '0' && s[pos] <= '9') {
        value = value * 10 + (s[pos] - '0');
        pos++;
        hasDigits = true;
    }
    if (!hasDigits && pos < (int)s.size()) {
        pos++; 
    }
    return value;
}

vector<Denom> parseWallet(const string& s, int& pos) {
    vector<Denom> wallet;
    expect(s, pos, '[');
    while (pos < (int)s.size()) {
        skipSpaces(s, pos);
        if (pos < (int)s.size() && s[pos] == ']') {
            pos++;
            break;
        }
        expect(s, pos, '[');
        int value = parseInt(s, pos);
        expect(s, pos, ',');
        int count = parseInt(s, pos);
        expect(s, pos, ']');

        if (value > 0 && count > 0) {
            wallet.push_back({ value, count });
        }
        skipSpaces(s, pos);
        if (pos < (int)s.size() && s[pos] == ',') {
            pos++;
        }
    }
    return wallet;
}

vector<Task> parseInput(const string& filename) {
    ifstream file(filename);
    vector<Task> tasks;
    if (!file.is_open()) return tasks;

    string content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    file.close();

    int pos = 0;
    expect(content, pos, '[');

    while (pos < (int)content.size()) {
        skipSpaces(content, pos);
        if (pos < (int)content.size() && content[pos] == ']') {
            pos++;
            break;
        }

        expect(content, pos, '{');
        Task task;

        while (pos < (int)content.size()) {
            skipSpaces(content, pos);
            if (pos < (int)content.size() && content[pos] == '}') {
                pos++;
                break;
            }

            string key = parseString(content, pos);
            expect(content, pos, ':');

            if (key == "wallet") {
                task.wallet = parseWallet(content, pos);
            }
            else if (key == "amount") {
                task.amount = parseInt(content, pos);
            }
            else if (key == "strategy") {
                task.strategy = parseString(content, pos);
            }

            skipSpaces(content, pos);
            if (pos < (int)content.size() && content[pos] == ',') {
                pos++;
            }
        }
        tasks.push_back(task);

        skipSpaces(content, pos);
        if (pos < (int)content.size() && content[pos] == ',') {
            pos++;
        }
    }
    return tasks;
}


string makeOutput(const vector<Task>& tasks) {
    string out = "[\n";
    for (int i = 0; i < (int)tasks.size(); i++) {
        out += "  {\n";
        out += "    \"dispense\": [";
        const auto& d = tasks[i].dispense;
        for (int j = 0; j < (int)d.size(); j++) {
            out += "[" + to_string(d[j].value) + ", " + to_string(d[j].count) + "]";
            if (j + 1 < (int)d.size()) {
                out += ", ";
            }
        }
        out += "]\n";
        out += "  }";
        if (i + 1 < (int)tasks.size()) {
            out += ",";
        }
        out += "\n";
    }
    out += "]\n";
    return out;
}

vector<int> bestSolution;
bool foundSolution;
int bestUniformDiff;

vector<long long> suffixMaxAmount;


int getUniformDiff(const vector<int>& cnt) {
    int mn = INT_MAX;
    int mx = 0;
    for (int x : cnt) {
        if (x < mn) mn = x;
        if (x > mx) mx = x;
    }
    return mx - mn;
}

void dfsGreedy(const vector<Denom>& w, int idx, int remain, vector<int>& current) {
    if (foundSolution) return; 

    if (remain == 0) {
        bestSolution = current;
        foundSolution = true;
        return;
    }

    if (idx >= (int)w.size() || remain > suffixMaxAmount[idx]) {
        return;
    }

    int maxTake = min((long long)w[idx].count, (long long)remain / w[idx].value);

    for (int take = maxTake; take >= 0; take--) {
        current[idx] = take;
        dfsGreedy(w, idx + 1, remain - take * w[idx].value, current);
        if (foundSolution) return;
    }
    current[idx] = 0;
}


void dfsUniform(const vector<Denom>& w, int idx, int remain, vector<int>& current) {
    if (remain == 0) {
        int curDiff = getUniformDiff(current);
        if (!foundSolution || curDiff < bestUniformDiff) {
            bestUniformDiff = curDiff;
            bestSolution = current;
            foundSolution = true;
        }
        return;
    }

    
    if (idx >= (int)w.size() || remain > suffixMaxAmount[idx]) {
        return;
    }

    int maxTake = min((long long)w[idx].count, (long long)remain / w[idx].value);

    for (int take = maxTake; take >= 0; take--) {
        current[idx] = take;
        dfsUniform(w, idx + 1, remain - take * w[idx].value, current);
    }
    current[idx] = 0;
}

vector<Denom> solve(vector<Denom> wallet, int amount, string strategy) {
    if (strategy == "MAX") {
        sort(wallet.begin(), wallet.end(), [](const Denom& a, const Denom& b) {
            return a.value > b.value;
            });
    }
    else {
        sort(wallet.begin(), wallet.end(), [](const Denom& a, const Denom& b) {
            return a.value < b.value;
            });
    }

    suffixMaxAmount.assign(wallet.size(), 0);
    long long current_sum = 0;
    for (int i = (int)wallet.size() - 1; i >= 0; i--) {
        current_sum += (long long)wallet[i].count * wallet[i].value;
        suffixMaxAmount[i] = current_sum;
    }

    bestSolution.clear();
    foundSolution = false;
    bestUniformDiff = INT_MAX;

    vector<int> current(wallet.size(), 0);

    if (strategy == "MAX" || strategy == "MIN") {
        dfsGreedy(wallet, 0, amount, current);
    }
    else if (strategy == "UNIFORM") {
        dfsUniform(wallet, 0, amount, current);
    }

    vector<Denom> result;
    if (!foundSolution) return result; 

    
    for (int i = 0; i < (int)wallet.size(); i++) {
        if (bestSolution[i] > 0) {
            result.push_back({ wallet[i].value, bestSolution[i] });
        }
    }

    sort(result.begin(), result.end(), [](const Denom& a, const Denom& b) {
        return a.value < b.value;
        });

    return result;
}

int main() {
    
    vector<Task> tasks = parseInput("input.json");

    for (auto& task : tasks) {
        task.dispense = solve(task.wallet, task.amount, task.strategy);
    }

   
    ofstream out("output.json");
    if (out.is_open()) {
        out << makeOutput(tasks);
        out.close();
    }

    return 0;
}