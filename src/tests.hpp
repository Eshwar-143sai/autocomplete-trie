// tests.hpp - built-in test cases. Each case has an ID, a type (Normal / Edge /
// Invalid), an expected output and the actual output produced by the Trie.
#pragma once
#include <cstdio>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "trie.hpp"

struct TestCase {
    std::string id, type, desc, expected, actual;
    bool pass;
};

namespace tests {

inline std::string join(const std::vector<Contact>& v) {
    if (v.empty()) return "(none)";
    std::string s;
    for (size_t i = 0; i < v.size(); i++) s += (i ? ", " : "") + v[i].name;
    return s;
}

inline const char* statusText(AddStatus s) {
    switch (s) {
        case AddStatus::Added: return "Added";
        case AddStatus::Duplicate: return "Duplicate";
        case AddStatus::InvalidName: return "InvalidName";
        case AddStatus::InvalidPhone: return "InvalidPhone";
    }
    return "?";
}

inline std::vector<TestCase> runAll() {
    std::vector<TestCase> r;
    auto check = [&](const std::string& type, const std::string& desc,
                     const std::string& expected, const std::string& actual) {
        char id[8];
        snprintf(id, sizeof id, "TC%02zu", r.size() + 1);
        r.push_back({id, type, desc, expected, actual, expected == actual});
    };
    std::string msg;

    {   // Normal: exact search
        Trie t;
        for (auto n : {"Aarav Sharma", "Aarti Rao", "Amit Kumar", "Ravi Shankar", "Rahul Verma"})
            t.add(n, "");
        Contact c;
        bool ok = t.find("Amit Kumar", &c);
        check("Normal", "Search an existing name", "Found: Amit Kumar",
              ok ? "Found: " + c.name : "Not found");
    }
    {   // Normal: prefix autocomplete, alphabetical order
        Trie t;
        for (auto n : {"Ravi Shankar", "Aarti Rao", "Aarav Sharma", "Amit Kumar", "Rahul Verma"})
            t.add(n, "");
        check("Normal", "Autocomplete prefix \"aa\" (inserted out of order)",
              "Aarav Sharma, Aarti Rao", join(t.autocomplete("aa")));
    }
    {   // Normal: count with prefix
        Trie t;
        for (auto n : {"Aarav Sharma", "Aarti Rao", "Amit Kumar", "Ravi Shankar", "Rahul Verma"})
            t.add(n, "");
        check("Normal", "Count names with prefix \"a\"", "3", std::to_string(t.countPrefix("a")));
    }
    {   // Normal: delete missing name
        Trie t;
        t.add("Ravi Shankar", "");
        check("Normal", "Delete a name that does not exist", "false, size=1",
              std::string(t.remove("Nobody Here") ? "true" : "false") + ", size=" + std::to_string(t.size()));
    }
    {   // Edge: empty structure
        Trie t;
        check("Edge", "Autocomplete on an empty trie", "(none)", join(t.autocomplete("a")));
    }
    {   // Edge: single item, add -> suggest -> delete -> empty again
        Trie t;
        t.add("Zoya", "");
        std::string a = join(t.autocomplete("z"));
        t.remove("Zoya");
        std::string b = "size=" + std::to_string(t.size()) + ", nodes=" + std::to_string(t.nodeCount());
        check("Edge", "One item: add, autocomplete \"z\", delete", "Zoya | size=0, nodes=0", a + " | " + b);
    }
    {   // Edge: duplicate insert
        Trie t;
        t.add("Ravi", "");
        AddStatus s = t.add("Ravi", "");
        check("Edge", "Insert the same name twice", "Duplicate, size=1",
              std::string(statusText(s)) + ", size=" + std::to_string(t.size()));
    }
    {   // Edge: one name is a prefix of another
        Trie t;
        t.add("Ann", ""); t.add("Anna", ""); t.add("Annabel", "");
        std::string before = join(t.autocomplete("ann"));
        t.remove("Ann");
        Contact c;
        bool annGone = !t.find("Ann", &c);
        bool annaStays = t.find("Anna", &c);
        check("Edge", "Name is a prefix of others; delete the short one",
              "Ann, Anna, Annabel | gone=1, longer kept=1 | Anna, Annabel",
              before + " | gone=" + (annGone ? "1" : "0") + ", longer kept=" + (annaStays ? "1" : "0") +
                  " | " + join(t.autocomplete("ann")));
    }
    {   // Edge: case-insensitive, original spelling kept
        Trie t;
        t.add("MEERA Iyer", "");
        Contact c;
        bool ok = t.find("meera iyer", &c);
        check("Edge", "Case-insensitive search keeps original spelling", "Found: MEERA Iyer",
              ok ? "Found: " + c.name : "Not found");
    }
    {   // Edge: extra whitespace
        Trie t;
        t.add("  Kiran    Rao  ", "");
        check("Edge", "Extra spaces are trimmed and collapsed", "Kiran Rao", join(t.all()));
    }
    {   // Edge: no match
        Trie t;
        t.add("Ravi", ""); t.add("Rahul", "");
        check("Edge", "Prefix with no matches (\"xyz\")", "(none)", join(t.autocomplete("xyz")));
    }
    {   // Edge: limit
        Trie t;
        for (auto n : {"Dev", "Dia", "Dan", "Don", "Dax"}) t.add(n, "");
        check("Edge", "Limit suggestions to 3 for prefix \"d\"", "Dan, Dax, Dev", join(t.autocomplete("d", 3)));
    }
    {   // Edge: empty prefix returns everything A-Z
        Trie t;
        t.add("Zoya", ""); t.add("Asha", ""); t.add("Meera", "");
        check("Edge", "Empty prefix lists all contacts A-Z", "Asha, Meera, Zoya", join(t.autocomplete("")));
    }
    {   // Invalid: empty name
        Trie t;
        AddStatus s = t.add("   ", "");
        check("Invalid", "Add an empty / blank name", "InvalidName, size=0",
              std::string(statusText(s)) + ", size=" + std::to_string(t.size()));
    }
    {   // Invalid: bad character
        Trie t;
        AddStatus s = t.add("R@vi", "");
        check("Invalid", "Add a name containing '@'", "InvalidName, size=0",
              std::string(statusText(s)) + ", size=" + std::to_string(t.size()));
    }
    {   // Invalid: bad phone
        Trie t;
        AddStatus s = t.add("Ravi", "12ab");
        check("Invalid", "Add a contact with phone \"12ab\"", "InvalidPhone, size=0",
              std::string(statusText(s)) + ", size=" + std::to_string(t.size()));
    }
    {   // Stress: insert many, delete all, memory fully released
        Trie t;
        std::mt19937 rng(7);
        std::vector<std::string> names;
        for (int i = 0; i < 1000; i++) {
            std::string s;
            int len = 3 + rng() % 8;
            for (int j = 0; j < len; j++) s += static_cast<char>('a' + rng() % 26);
            if (t.add(s, "") == AddStatus::Added) names.push_back(s);
        }
        size_t added = names.size();
        for (auto& n : names) t.remove(n);
        check("Edge", "Insert ~1000 random names then delete them all (nodes freed)",
              "added>990, size=0, nodes=0",
              std::string(added > 990 ? "added>990" : "added<=990") + ", size=" + std::to_string(t.size()) +
                  ", nodes=" + std::to_string(t.nodeCount()));
    }
    return r;
}

inline int printReport(const std::vector<TestCase>& r, bool tsv) {
    int failed = 0;
    for (const auto& t : r) {
        if (!t.pass) failed++;
        if (tsv) {
            std::cout << t.id << '\t' << t.type << '\t' << t.desc << '\t' << t.expected << '\t' << t.actual
                      << '\t' << (t.pass ? "PASS" : "FAIL") << '\n';
        } else {
            std::cout << t.id << " [" << t.type << (t.type == "Edge" ? "   " : t.type == "Normal" ? " " : "") << "] "
                      << t.desc << "  ->  " << (t.pass ? "PASS" : "FAIL") << '\n';
            if (!t.pass) std::cout << "      expected: " << t.expected << "\n      actual  : " << t.actual << '\n';
        }
    }
    if (!tsv)
        std::cout << "\n" << (r.size() - failed) << " / " << r.size() << " test cases passed.\n";
    return failed;
}

}  // namespace tests
