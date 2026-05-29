#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <climits>
#include <map>

using namespace std;

struct TestCase {
    vector<pair<int, int>> wallet; 
    int amount;
    string strategy;
};

size_t findMatchingBracket(const string& str, size_t openPos, char openBracket, char closeBracket) {
    int counter = 1;
    for (size_t i = openPos + 1; i < str.length(); i++) {
        if (str[i] == openBracket) counter++;
        else if (str[i] == closeBracket) {
            counter--;
            if (counter == 0) return i;
        }
    }
    return string::npos;
}

string cleanString(const string& str) {
    string result;
    bool inQuotes = false;
    for (char c : str) {
        if (c == '"') inQuotes = !inQuotes;
        if (inQuotes) {
            result += c;
        }
        else {
            if (c != ' ' && c != '\n' && c != '\r' && c != '\t') {
                result += c;
            }
        }
    }
    return result;
}

vector<TestCase> parseInput(const string& filename) {
    ifstream file(filename);
    if (!file.is_open()) {
        cerr << "Ошибка: нельзя открыть файл " << filename << endl;
        return {};
    }

    string content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    file.close();

    string clean = cleanString(content);
    vector<TestCase> tests;
    size_t pos = 0;

    while (true) {
        pos = clean.find('{', pos);
        if (pos == string::npos) break;

        size_t objEnd = findMatchingBracket(clean, pos, '{', '}');
        if (objEnd == string::npos) break;

        string objStr = clean.substr(pos, objEnd - pos + 1);
        TestCase tc;
        tc.amount = -1;

        size_t walletPos = objStr.find("\"wallet\"");
        if (walletPos != string::npos) {
            size_t arrayStart = objStr.find('[', walletPos);
            if (arrayStart != string::npos) {
                size_t arrayEnd = findMatchingBracket(objStr, arrayStart, '[', ']');
                if (arrayEnd != string::npos) {
                    string walletStr = objStr.substr(arrayStart + 1, arrayEnd - arrayStart - 1);
                    size_t pairPos = 0;
                    while (true) {
                        size_t openBracket = walletStr.find('[', pairPos);
                        if (openBracket == string::npos) break;
                        size_t closeBracket = findMatchingBracket(walletStr, openBracket, '[', ']');
                        if (closeBracket == string::npos) break;

                        string pairStr = walletStr.substr(openBracket + 1, closeBracket - openBracket - 1);
                        size_t comma = pairStr.find(',');
                        if (comma != string::npos) {
                            int denom = stoi(pairStr.substr(0, comma));
                            int count = stoi(pairStr.substr(comma + 1));
                            tc.wallet.push_back({ denom, count });
                        }
                        pairPos = closeBracket + 1;
                    }
                }
            }
        }

        size_t amountPos = objStr.find("\"amount\"");
        if (amountPos != string::npos) {
            size_t colonPos = objStr.find(':', amountPos);
            if (colonPos != string::npos) {
                size_t numStart = colonPos + 1;
                while (numStart < objStr.length() && !isdigit(objStr[numStart])) numStart++;
                size_t numEnd = numStart;
                while (numEnd < objStr.length() && isdigit(objStr[numEnd])) numEnd++;
                if (numStart < numEnd) {
                    tc.amount = stoi(objStr.substr(numStart, numEnd - numStart));
                }
            }
        }

        size_t strategyPos = objStr.find("\"strategy\"");
        if (strategyPos != string::npos) {
            size_t colonPos = objStr.find(':', strategyPos);
            if (colonPos != string::npos) {
                size_t quoteStart = objStr.find('"', colonPos + 1);
                size_t quoteEnd = objStr.find('"', quoteStart + 1);
                if (quoteStart != string::npos && quoteEnd != string::npos) {
                    tc.strategy = objStr.substr(quoteStart + 1, quoteEnd - quoteStart - 1);
                }
            }
        }

        if (tc.amount != -1) {
            tests.push_back(tc);
        }
        pos = objEnd + 1;
    }
    return tests;
}

bool backtrackMAX(const vector<pair<int, int>>& wallet, int index, int remAmount, vector<pair<int, int>>& current, vector<pair<int, int>>& result) {
    if (remAmount == 0) {
        result = current;
        return true;
    }
    if (index >= wallet.size()) return false;

    int denom = wallet[index].first;
    int maxCount = min(wallet[index].second, remAmount / denom);

    for (int count = maxCount; count >= 0; count--) {
        if (count > 0) {
            current.push_back({ denom, count });
        }
        if (backtrackMAX(wallet, index + 1, remAmount - count * denom, current, result)) {
            return true;
        }
        if (count > 0) {
            current.pop_back();
        }
    }
    return false;
}

vector<pair<int, int>> solveMAX(vector<pair<int, int>>& wallet, int amount) {
    vector<pair<int, int>> sortedWallet = wallet;
    sort(sortedWallet.begin(), sortedWallet.end(), [](const auto& a, const auto& b) {
        return a.first > b.first;
        });

    vector<pair<int, int>> current, result;
    if (backtrackMAX(sortedWallet, 0, amount, current, result)) {
        sort(result.begin(), result.end());
        return result;
    }
    return {};
}

vector<pair<int, int>> solveMIN(vector<pair<int, int>>& wallet, int amount) {
    vector<pair<int, int>> sortedWallet = wallet;
    sort(sortedWallet.begin(), sortedWallet.end());
    int n = sortedWallet.size();

    vector<int> dp(amount + 1, -1);
    vector<int> parent(amount + 1, -1);
    dp[0] = 0;

    for (int i = 0; i < n; i++) {
        int denom = sortedWallet[i].first;
        int limit = sortedWallet[i].second;

        vector<int> used_now(amount + 1, 0);

        for (int sum = 0; sum <= amount - denom; sum++) {
            if (dp[sum] != -1 && dp[sum + denom] == -1 && used_now[sum] < limit) {
                dp[sum + denom] = i;
                parent[sum + denom] = sum;
                used_now[sum + denom] = used_now[sum] + 1;
            }
        }
    }

    if (dp[amount] == -1) return {};

    map<int, int> counts;
    int curr = amount;
    while (curr > 0) {
        int idx = dp[curr];
        counts[sortedWallet[idx].first]++;
        curr = parent[curr];
    }

    vector<pair<int, int>> result;
    for (auto& p : counts) {
        result.push_back(p);
    }
    return result;
}

int calculateDifference(const map<int, int>& usedMap, const vector<pair<int, int>>& wallet) {
    int maxCount = 0;
    int minCount = INT_MAX;
    for (auto& [denom, totalCount] : wallet) {
        int usedCount = usedMap.count(denom) ? usedMap.at(denom) : 0;
        maxCount = max(maxCount, usedCount);
        minCount = min(minCount, usedCount);
    }
    return maxCount - minCount;
}

void findUniform(const vector<pair<int, int>>& wallet, const vector<vector<bool>>& attainable,
    int index, int remAmount, map<int, int>& current, map<int, int>& best, int& bestDiff) {
    if (remAmount == 0) {
        int diff = calculateDifference(current, wallet);
        if (diff < bestDiff) {
            bestDiff = diff;
            best = current;
        }
        return;
    }
    if (index >= wallet.size()) return;

    if (bestDiff == 0) return;

    int denom = wallet[index].first;
    int maxUse = min(wallet[index].second, remAmount / denom);

    for (int use = maxUse; use >= 0; use--) {
        int nextAmount = remAmount - use * denom;

        if (attainable[index + 1][nextAmount]) {
            if (use > 0) current[denom] = use;

            findUniform(wallet, attainable, index + 1, nextAmount, current, best, bestDiff);

            if (use > 0) current.erase(denom);
        }
    }
}

vector<pair<int, int>> solveUNIFORM(vector<pair<int, int>>& wallet, int amount) {
    vector<pair<int, int>> sortedWallet = wallet;
    sort(sortedWallet.begin(), sortedWallet.end());
    int n = sortedWallet.size();

    vector<vector<bool>> attainable(n + 1, vector<bool>(amount + 1, false));
    attainable[n][0] = true;

    for (int i = n - 1; i >= 0; i--) {
        int denom = sortedWallet[i].first;
        int limit = sortedWallet[i].second;
        for (int sum = 0; sum <= amount; sum++) {
            if (attainable[i + 1][sum]) {
                for (int k = 0; k <= limit && sum + k * denom <= amount; k++) {
                    attainable[i][sum + k * denom] = true;
                }
            }
        }
    }

    if (!attainable[0][amount]) return {};

    map<int, int> current, best;
    int bestDiff = INT_MAX;

    findUniform(sortedWallet, attainable, 0, amount, current, best, bestDiff);

    vector<pair<int, int>> result;
    for (auto& p : best) {
        result.push_back(p);
    }
    return result;
}

void writeOutput(const string& filename, const vector<vector<pair<int, int>>>& allResults) {
    ofstream file(filename);
    if (!file.is_open()) {
        cerr << "Ошибка, нельзя открыть файл " << filename << endl;
        return;
    }

    file << "[\n";
    for (size_t i = 0; i < allResults.size(); i++) {
        if (i > 0) file << ",\n";
        file << "  {\n";
        file << "    \"dispense\": [";
        for (size_t j = 0; j < allResults[i].size(); j++) {
            if (j > 0) file << ", ";
            file << "[" << allResults[i][j].first << ", " << allResults[i][j].second << "]";
        }
        file << "]\n";
        file << "  }";
    }
    file << "\n]\n";
    file.close();
}

int main() {
    ios_base::sync_with_stdio(false);
    cin.tie(NULL);

    vector<TestCase> tests = parseInput("input.json");
    if (tests.empty()) {
        cerr << "Ошибка: не найдены допустимые тестовые примеры или отсутствует файл input.json" << endl;
        return 1;
    }

    vector<vector<pair<int, int>>> allResults;

    for (size_t i = 0; i < tests.size(); i++) {
        auto& tc = tests[i];
        vector<pair<int, int>> dispense;

        if (tc.strategy == "MAX") {
            dispense = solveMAX(tc.wallet, tc.amount);
        }
        else if (tc.strategy == "MIN") {
            dispense = solveMIN(tc.wallet, tc.amount);
        }
        else if (tc.strategy == "UNIFORM") {
            dispense = solveUNIFORM(tc.wallet, tc.amount);
        }

        allResults.push_back(dispense);
    }

    writeOutput("output.json", allResults);
    return 0;
}
