// main.cpp - Autocomplete with a Trie (contact names)
// Menu-driven program; loops until the user chooses 0 (Exit).
//
// Build : g++ -std=c++17 -O2 -Wall -Wextra -o autocomplete src/main.cpp
// Run   : ./autocomplete            (menu)
//         ./autocomplete --test     (run built-in test cases)
//         ./autocomplete --bench    (run timing benchmark)
//         ./autocomplete --echo < tests/session_demo.txt   (replay a scripted session)

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "benchmark.hpp"
#include "tests.hpp"
#include "trie.hpp"

// ---------- input helpers ----------
static bool g_echo = false;  // --echo: print each input line (useful when input is redirected from a file)

static bool readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt << std::flush;
    if (!std::getline(std::cin, out)) return false;  // EOF
    if (!out.empty() && out.back() == '\r') out.pop_back();
    if (g_echo) std::cout << out << "\n";
    return true;
}

// Returns -1 for anything that is not a whole number.
static int parseInt(const std::string& s) {
    std::string t = util::trimCollapse(s);
    if (t.empty() || t.size() > 6) return -1;
    for (unsigned char c : t)
        if (!std::isdigit(c)) return -1;
    return std::atoi(t.c_str());
}

// ---------- output helpers ----------
static void printContacts(const std::vector<Contact>& list) {
    for (size_t i = 0; i < list.size(); i++) {
        std::printf("  %2zu. %-28s %s\n", i + 1, list[i].name.c_str(),
                    list[i].phone.empty() ? "(no phone)" : list[i].phone.c_str());
    }
}

static void loadSamples(Trie& t) {
    const char* names[] = {"Aarav Sharma", "Aarti Rao",     "Aditya Verma",  "Aisha Khan",    "Akash Gupta",
                           "Amit Kumar",   "Ananya Iyer",   "Anil Reddy",    "Anita Desai",   "Anjali Nair",
                           "Arjun Mehta",  "Arun Prasad",   "Bhavna Joshi",  "Deepak Singh",  "Divya Menon",
                           "Farhan Ali",   "Gauri Patil",   "Ishaan Malhotra", "Kavya Rao",   "Kiran Kumar",
                           "Meera Iyer",   "Neha Sharma",   "Rahul Verma",   "Ravi Shankar",  "Riya Kapoor",
                           "Rohan Das",    "Sanjay Gowda",  "Sneha Pillai",  "Suresh Babu",   "Zoya Khan"};
    int added = 0, i = 0;
    for (const char* n : names) {
        char phone[16];
        std::snprintf(phone, sizeof phone, "98450%05d", (i++ * 7919) % 100000);
        if (t.add(n, phone) == AddStatus::Added) added++;
    }
    std::cout << "Loaded " << added << " sample contacts (" << t.size() << " in total).\n";
}

// ---------- menu actions ----------
static void addContact(Trie& t) {
    std::string name, phone, msg;
    if (!readLine("Enter name: ", name)) return;
    if (!readLine("Enter 10-digit phone (press Enter to skip): ", phone)) return;
    phone = util::trimCollapse(phone);
    switch (t.add(name, phone, &msg)) {
        case AddStatus::Added: std::cout << "Added '" << util::trimCollapse(name) << "'.\n"; break;
        case AddStatus::Duplicate: std::cout << "Not added: " << msg << "\n"; break;
        default: std::cout << "Invalid input: " << msg << "\n"; break;
    }
}

static void searchContact(const Trie& t) {
    std::string name;
    if (!readLine("Enter full name to search: ", name)) return;
    Contact c;
    if (t.find(name, &c))
        std::cout << "Found: " << c.name << "  " << (c.phone.empty() ? "(no phone)" : c.phone) << "\n";
    else
        std::cout << "'" << util::trimCollapse(name) << "' was not found.\n";
}

static void autocompleteMenu(const Trie& t) {
    std::string prefix, lim;
    if (!readLine("Enter prefix: ", prefix)) return;
    if (!readLine("Max suggestions [10]: ", lim)) return;
    int k = lim.empty() ? 10 : parseInt(lim);
    if (k <= 0) { std::cout << "Invalid number; using 10.\n"; k = 10; }
    auto res = t.autocomplete(prefix, static_cast<size_t>(k));
    size_t total = t.countPrefix(prefix);
    if (res.empty()) {
        std::cout << "No contact starts with '" << util::trimCollapse(prefix) << "'.\n";
        return;
    }
    std::cout << "Showing " << res.size() << " of " << total << " match(es):\n";
    printContacts(res);
}

// Simulates typing: shows the top-3 suggestions after every character.
static void liveDemo(const Trie& t) {
    std::string text;
    if (!readLine("Type a name to 'type' character by character: ", text)) return;
    text = util::trimCollapse(text);
    if (text.empty()) { std::cout << "Nothing typed.\n"; return; }
    for (size_t i = 1; i <= text.size(); i++) {
        std::string p = text.substr(0, i);
        auto res = t.autocomplete(p, 3);
        std::printf("  \"%s\"  (%zu match%s)\n", p.c_str(), t.countPrefix(p), t.countPrefix(p) == 1 ? "" : "es");
        for (auto& c : res) std::cout << "      -> " << c.name << "\n";
    }
}

static void deleteContact(Trie& t) {
    std::string name;
    if (!readLine("Enter full name to delete: ", name)) return;
    if (t.remove(name))
        std::cout << "Deleted '" << util::trimCollapse(name) << "'.\n";
    else
        std::cout << "'" << util::trimCollapse(name) << "' was not found; nothing deleted.\n";
}

static void countMenu(const Trie& t) {
    std::string p;
    if (!readLine("Enter prefix: ", p)) return;
    std::cout << t.countPrefix(p) << " contact(s) start with '" << util::trimCollapse(p) << "'.\n";
}

static void showAll(const Trie& t) {
    if (t.size() == 0) { std::cout << "The contact list is empty.\n"; return; }
    std::cout << t.size() << " contact(s), A-Z:\n";
    printContacts(t.all());
}

static void showStats(const Trie& t) {
    size_t chars = t.totalChars(), nodes = t.nodeCount();
    std::cout << "Contacts stored        : " << t.size() << "\n"
              << "Trie nodes (no root)   : " << nodes << "\n"
              << "Characters stored      : " << chars << "\n"
              << "Height of the trie     : " << t.height() << "\n";
    if (chars > 0)
        std::printf("Prefix sharing saved   : %zu nodes (%.1f%%)\n", chars - nodes,
                    100.0 * static_cast<double>(chars - nodes) / static_cast<double>(chars));
}

static void printMenu() {
    std::cout << "\n===== Contact Autocomplete (Trie) =====\n"
                 " 1. Add contact\n"
                 " 2. Search contact (exact name)\n"
                 " 3. Autocomplete by prefix\n"
                 " 4. Live typing demo\n"
                 " 5. Delete contact\n"
                 " 6. Count contacts with a prefix\n"
                 " 7. Display all contacts (A-Z)\n"
                 " 8. Load sample contacts\n"
                 " 9. Trie statistics\n"
                 "10. Run timing benchmark\n"
                 "11. Run built-in test cases\n"
                 " 0. Exit\n";
}

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--echo") g_echo = true;
    if (argc > 1 && !g_echo) {
        std::string a = argv[1];
        if (a == "--test" || a == "--test-tsv") {
            return tests::printReport(tests::runAll(), a == "--test-tsv") == 0 ? 0 : 1;
        }
        if (a == "--bench") { bench::run(std::cout); return 0; }
        std::cout << "Usage: " << argv[0] << " [--test | --test-tsv | --bench | --echo]\n";
        return 1;
    }

    Trie trie;
    std::string line;
    while (true) {
        printMenu();
        if (!readLine("Enter your choice: ", line)) { std::cout << "\n"; break; }  // EOF -> exit
        switch (parseInt(line)) {
            case 1: addContact(trie); break;
            case 2: searchContact(trie); break;
            case 3: autocompleteMenu(trie); break;
            case 4: liveDemo(trie); break;
            case 5: deleteContact(trie); break;
            case 6: countMenu(trie); break;
            case 7: showAll(trie); break;
            case 8: loadSamples(trie); break;
            case 9: showStats(trie); break;
            case 10: bench::run(std::cout); break;
            case 11: tests::printReport(tests::runAll(), false); break;
            case 0: std::cout << "Goodbye!\n"; return 0;
            default: std::cout << "Invalid choice. Please enter a number from 0 to 11.\n";
        }
    }
    return 0;
}
