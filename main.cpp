// main.cpp — Voice Controlled Task assistant 
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>  
#include <ctime>
#include <regex>
#include <algorithm>
#include <cstdio>
#include <iomanip>
using namespace std;

struct Task {
    int id;
    string desc;
    string dateAdded;
    bool completed;
    Task(int i, const string& d) : id(i), desc(d), completed(false) {
        time_t now = time(nullptr);
        char buf[64];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
        dateAdded = buf;
    }
};

vector<Task> tasks;
int nextId = 1;

// -------------------- File Handling ---------------------
void loadTasks(const string& path = "tasks.txt") {
    tasks.clear();
    ifstream in(path);
    if (!in.is_open()) return;
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        string idStr, desc, date, comp;
        getline(ss, idStr, '|');
        getline(ss, desc, '|');
        getline(ss, date, '|');
        getline(ss, comp, '|');
        if (idStr.empty()) continue;
        int id = stoi(idStr);
        Task t(id, desc);
        t.dateAdded = date;
        t.completed = (comp == "1");
        tasks.push_back(t);
        if (id >= nextId) nextId = id + 1;
    }
    in.close();
}

void saveTasks(const string& path = "tasks.txt") {
    ofstream out(path);
    for (const auto& t : tasks) {
        out << t.id << "|" << t.desc << "|" << t.dateAdded << "|" << (t.completed ? "1" : "0") << "\n";
    }
    out.close();
}

// -------------------- Task Operations ---------------------
void addTask(const string& desc) {
    Task t(nextId++, desc);
    tasks.push_back(t);
    saveTasks();
    cout << "✅ Added task: ID " << t.id << " - " << t.desc << "\n";
}

bool deleteTaskById(int id) {
    for (auto it = tasks.begin(); it != tasks.end(); ++it) {
        if (it->id == id) {
            cout << "🗑️ Deleted task: ID " << it->id << " - " << it->desc << "\n";
            tasks.erase(it);
            saveTasks();
            return true;
        }
    }
    cout << "❌ Task with ID " << id << " not found.\n";
    return false;
}

bool deleteTaskByName(const string& name) {
    string lowerName = name;
    transform(lowerName.begin(), lowerName.end(), lowerName.begin(), ::tolower);
    for (auto it = tasks.begin(); it != tasks.end(); ++it) {
        string tdescLower = it->desc;
        transform(tdescLower.begin(), tdescLower.end(), tdescLower.begin(), ::tolower);
        if (tdescLower.find(lowerName) != string::npos) {
            cout << "🗑️ Deleted by name: \"" << it->desc << "\" (ID: " << it->id << ")\n";
            tasks.erase(it);
            saveTasks();
            return true;
        }
    }
    cout << "❌ No task found matching: \"" << name << "\"\n";
    return false;
}

// -------------------- Pretty Table View ---------------------
string truncateStr(const string& s, size_t maxLen) {
    if (s.size() <= maxLen) return s;
    if (maxLen <= 3) return s.substr(0, maxLen);
    return s.substr(0, maxLen - 3) + "...";
}

void showTasks() {
    const int idW = 5;
    const int descW = 45;
    const int dateW = 20;
    const int totalW = idW + descW + dateW + 8;

    cout << "+" << string(totalW - 2, '=') << "+\n";
    cout << "| " << left << setw(totalW - 4) << " TO-DO LIST " << "|\n";
    cout << "+" << string(totalW - 2, '=') << "+\n";

    if (tasks.empty()) {
        cout << "| " << left << setw(totalW - 4) << "🎉 No tasks. You're all caught up!" << " |\n";
        cout << "+" << string(totalW - 2, '=') << "+\n";
        return;
    }

    cout << "| " << left << setw(idW) << "ID"
         << " | " << left << setw(descW) << "Description"
         << " | " << left << setw(dateW) << "Added"
         << " |\n";
    cout << "+" << string(idW + 2, '-') << "+"
         << string(descW + 2, '-') << "+"
         << string(dateW + 2, '-') << "+\n";

    for (const auto& t : tasks) {
        string desc = truncateStr(t.desc, descW);
        cout << "| " << right << setw(idW) << t.id
             << " | " << left << setw(descW) << desc
             << " | " << left << setw(dateW) << t.dateAdded << " |\n";
    }

    cout << "+" << string(totalW - 2, '=') << "+\n";
    cout << tasks.size() << " task(s) listed.\n";
}

// -------------------- Voice Capture (Python Google recognizer) ---------------------
string captureVoiceCommand() {
    const string py = "python";
    const string script = "listen_google.py";
    const string outFile = "voice_in.txt";
    remove(outFile.c_str());

    int listenSeconds = 12;
    string cmd = py + " " + script + " " + to_string(listenSeconds);

    cout << "\n🎤 Starting external recognizer (Google)...\n";
    cout << " -> Running: " << cmd << "\n";

    int rc = system(cmd.c_str());
    (void)rc;

    ifstream in(outFile, ios::binary);
    string text;
    if (in.is_open()) {
        getline(in, text);
        in.close();
    }

    // Remove BOM
    if (text.size() >= 3 &&
        static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB &&
        static_cast<unsigned char>(text[2]) == 0xBF)
        text = text.substr(3);

    text = regex_replace(text, regex("^\\s+|\\s+$"), "");
    transform(text.begin(), text.end(), text.begin(), ::tolower);

    cout << "Recognized (Google): \"" << text << "\"\n";
    return text;
}

// -------------------- Voice Command Handler ---------------------
void handleRecognizedCommand(const string& raw) {
    string lower = raw;
    transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
    if (lower.empty()) { cout << "No speech recognized. Try again.\n"; return; }

    if (lower.find("show") != string::npos || lower.find("list") != string::npos) {
        showTasks();
        return;
    }

    smatch m;
    regex delIdRegex("\\b(delete|remove)\\b\\s*(?:task\\s*)?(\\d+)\\b", regex::icase);
    if (regex_search(lower, m, delIdRegex) && m.size() >= 3) {
        int id = stoi(m[2].str());
        deleteTaskById(id);
        return;
    }

    regex delNameRegex("\\b(delete|remove)\\b\\s*(?:task\\s*)?(.*)", regex::icase);
    if (regex_search(lower, m, delNameRegex) && m.size() >= 2) {
        string possible = m[2].str();
        possible = regex_replace(possible, regex("^\\s+|\\s+$"), "");
        if (!possible.empty()) {
            deleteTaskByName(possible);
            return;
        }
    }

    regex addRegex("\\b(add|insert|create|new task)\\b\\s*(.*)", regex::icase);
    if (regex_search(lower, m, addRegex) && m.size() >= 3) {
        string desc = m[2].str();
        desc = regex_replace(desc, regex("^\\s+|\\s+$"), "");
        if (!desc.empty()) { addTask(desc); return; }
    }

    cout << "Command not recognized. Try saying:\n";
    cout << "  'Add buy milk tomorrow'\n";
    cout << "  'Delete 2'\n";
    cout << "  'Delete buy milk'\n";
    cout << "  'Show tasks'\n";
}

// -------------------- MAIN ---------------------
int main() {
    cout << "\n============================================\n";
    cout << "  Voice-Controlled Task Manager (prototype)\n";
    cout << "  Uses Google speech via listen_google.py\n";
    cout << "============================================\n";

    loadTasks();

    while (true) {
        cout << "\nPress ENTER to listen, or type 'quit' to exit: ";
        string input;
        getline(cin, input);
        string low = input;
        transform(low.begin(), low.end(), low.begin(), ::tolower);
        if (low == "quit" || low == "exit") break;

        string recognized = captureVoiceCommand();
        handleRecognizedCommand(recognized);
    }

    cout << "Exiting...\n";
    return 0;
}
