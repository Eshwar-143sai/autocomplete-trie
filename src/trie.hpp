// trie.hpp - a prefix tree (trie) for contact-name autocomplete.
// Written from scratch: no STL tree/set/trie is used for the main logic.
//
// Each node stores:
//   next   : children, keyed by the next character (std::map keeps them in
//            ASCII order, so a DFS returns names in alphabetical order)
//   isEnd  : true if a stored name finishes at this node
//   pass   : how many stored names pass through this node (its subtree size).
//            This makes "count names with prefix" O(L) and makes delete easy.
//   name   : original spelling of the name (only when isEnd)
//   phone  : phone number (only when isEnd, may be empty)
#pragma once
#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "utils.hpp"

struct Contact {
    std::string name;
    std::string phone;
};

enum class AddStatus { Added, Duplicate, InvalidName, InvalidPhone };

class Trie {
    struct Node {
        std::map<char, Node*> next;
        bool isEnd = false;
        int pass = 0;
        std::string name, phone;
    };

    Node* root_;
    size_t words_ = 0;       // number of stored contacts
    size_t nodes_ = 0;       // nodes in the trie, not counting the root
    size_t totalChars_ = 0;  // sum of key lengths (to show prefix sharing)

    // ---------- helpers ----------
    // Follow `key` from the root; nullptr if the path does not exist.
    const Node* walk(const std::string& key) const {
        const Node* cur = root_;
        for (char c : key) {
            auto it = cur->next.find(c);
            if (it == cur->next.end()) return nullptr;
            cur = it->second;
        }
        return cur;
    }

    // Free a whole subtree; returns how many nodes were freed.
    static size_t destroy(Node* n) {
        size_t freed = 1;
        for (auto& kv : n->next) freed += destroy(kv.second);
        delete n;
        return freed;
    }

    // DFS in alphabetical order. A node's own word comes before its children
    // ("ann" before "anna"). limit == 0 means "no limit".
    static void collect(const Node* n, std::vector<Contact>& out, size_t limit) {
        if (limit && out.size() >= limit) return;
        if (n->isEnd) out.push_back({n->name, n->phone});
        for (const auto& kv : n->next) {
            if (limit && out.size() >= limit) return;
            collect(kv.second, out, limit);
        }
    }

    static size_t height(const Node* n) {
        size_t h = 0;
        for (const auto& kv : n->next) h = std::max(h, 1 + height(kv.second));
        return h;
    }

   public:
    Trie() : root_(new Node()) {}
    ~Trie() { destroy(root_); }
    Trie(const Trie&) = delete;
    Trie& operator=(const Trie&) = delete;

    size_t size() const { return words_; }
    size_t nodeCount() const { return nodes_; }
    size_t totalChars() const { return totalChars_; }
    size_t height() const { return height(root_); }

    void clear() {
        destroy(root_);
        root_ = new Node();
        words_ = nodes_ = totalChars_ = 0;
    }

    // ---------- INSERT: O(L) ----------
    AddStatus add(const std::string& rawName, const std::string& rawPhone, std::string* msg = nullptr) {
        std::string display = util::trimCollapse(rawName);
        std::string err = util::validateName(display);
        if (!err.empty()) { if (msg) *msg = err; return AddStatus::InvalidName; }
        err = util::validatePhone(rawPhone);
        if (!err.empty()) { if (msg) *msg = err; return AddStatus::InvalidPhone; }

        std::string key = util::toLower(display);
        const Node* existing = walk(key);
        if (existing && existing->isEnd) {
            if (msg) *msg = "'" + existing->name + "' already exists.";
            return AddStatus::Duplicate;
        }

        Node* cur = root_;
        cur->pass++;
        for (char c : key) {
            Node*& child = cur->next[c];
            if (!child) { child = new Node(); nodes_++; }
            child->pass++;
            cur = child;
        }
        cur->isEnd = true;
        cur->name = display;
        cur->phone = rawPhone;
        words_++;
        totalChars_ += key.size();
        return AddStatus::Added;
    }

    // ---------- SEARCH (exact): O(L) ----------
    bool find(const std::string& rawName, Contact* out = nullptr) const {
        const Node* n = walk(util::normalizeKey(rawName));
        if (!n || !n->isEnd) return false;
        if (out) *out = {n->name, n->phone};
        return true;
    }

    // ---------- DELETE: O(L) ----------
    // Walk down decrementing `pass`; the first node whose count drops to 0 is
    // the start of a branch used only by this name, so the whole branch is freed.
    bool remove(const std::string& rawName) {
        std::string key = util::normalizeKey(rawName);
        const Node* n = walk(key);
        if (!n || !n->isEnd) return false;

        Node* cur = root_;
        cur->pass--;
        for (char c : key) {
            auto it = cur->next.find(c);
            Node* child = it->second;
            if (--child->pass == 0) {
                nodes_ -= destroy(child);
                cur->next.erase(it);
                words_--;
                totalChars_ -= key.size();
                return true;
            }
            cur = child;
        }
        // Name is a prefix of longer names: keep the nodes, just unmark.
        cur->isEnd = false;
        cur->name.clear();
        cur->phone.clear();
        words_--;
        totalChars_ -= key.size();
        return true;
    }

    // ---------- AUTOCOMPLETE: O(L + output) ----------
    // All contacts starting with `rawPrefix`, A-Z. limit == 0 means all.
    std::vector<Contact> autocomplete(const std::string& rawPrefix, size_t limit = 0) const {
        std::vector<Contact> out;
        const Node* n = walk(util::normalizePrefix(rawPrefix));
        if (n) collect(n, out, limit);
        return out;
    }

    // ---------- COUNT WITH PREFIX: O(L) ----------
    size_t countPrefix(const std::string& rawPrefix) const {
        const Node* n = walk(util::normalizePrefix(rawPrefix));
        return n ? static_cast<size_t>(n->pass) : 0;
    }

    std::vector<Contact> all() const { return autocomplete("", 0); }
};
