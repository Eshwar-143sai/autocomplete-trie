# Autocomplete with a Trie

A menu-driven C++ program that stores contact names in a **trie (prefix tree)** and suggests matching names as you type a prefix.

*DSA II micro project, title no. 10 (Trees, Challenging), VIII B.Tech CSE AIML.*

## Features

- Add a contact (name + optional 10-digit phone); duplicates, empty names, illegal characters and bad phone numbers are rejected
- Exact search (case-insensitive, original spelling is shown)
- **Autocomplete by prefix**, A-Z order, with a maximum number of suggestions and the total match count
- **Live typing demo**: top-3 suggestions after every typed character
- Delete a contact (frees the tree branch only that name used)
- Count contacts with a prefix in O(L)
- Display all contacts A-Z, load 30 sample contacts, show trie statistics
- Built-in **17 test cases** and a **timing benchmark** (n = 1,000 / 10,000 / 1,00,000), both runnable from the menu

## Data structures used and why

| Structure | Why |
|---|---|
| **Trie** (own implementation, `src/trie.hpp`) | Names that share a prefix share a path, so "all names starting with *ana*" is a short walk down the tree plus a traversal of the subtree. Cost depends on the prefix length, not on how many contacts are stored. |
| `std::map<char, Node*>` for the children of a node | Keeps children in ASCII order, so a depth-first walk returns names A-Z without sorting. Allocates only the children that exist (an array of 128 pointers per node would need hundreds of MB for 1,00,000 names). |
| `pass` counter in every node | Number of names in the node's subtree. Gives prefix counts in O(L) and lets delete free exactly the branch that only the deleted name used. |
| `isEnd` flag | A name can be a prefix of another name (Ann / Anna). |

## Complexity

L = length of the name/prefix, k = suggestions requested, L<sub>max</sub> = longest stored name, n = stored names, S = nodes below the prefix node.

| Operation | Time | Extra space |
|---|---|---|
| Insert | O(L) | O(L) |
| Search (exact) | O(L) | O(1) |
| Delete | O(L) | O(1) |
| Count with prefix | O(L) | O(1) |
| Autocomplete, top k | O(L + k·L<sub>max</sub>) | O(k·L<sub>max</sub>) |
| Autocomplete, all | O(L + S) | O(S) |
| Whole structure | | O(n·L) worst case |
| *Naive scan (baseline)* | *O(n·L) per query* | *O(k)* |

Measured on the machine in `results/benchmark_results.txt` (median of 5 runs, top-5 autocomplete, 3-letter prefix):

| n | insert all (ms) | search / op (us) | trie autocomplete (us) | naive scan (us) |
|---|---|---|---|---|
| 1,000 | 0.80 | 0.40 | 0.35 | 1.98 |
| 10,000 | 22.68 | 1.96 | 2.63 | 18.19 |
| 1,00,000 | 459.88 | 4.07 | 14.88 | 231.94 |

Your own numbers will differ with your computer: run `./autocomplete --bench` and update this table.

## How to compile and run

Needs a C++17 compiler (g++ or clang++). No external libraries.

```bash
# Linux / macOS / MinGW (Windows)
g++ -std=c++17 -O2 -Wall -Wextra -o autocomplete src/main.cpp
./autocomplete              # menu (on Windows: autocomplete.exe)

# or with make
make && ./autocomplete
```

Other modes:

```bash
./autocomplete --test                              # run the 17 test cases
./autocomplete --bench                             # timing benchmark
./autocomplete --echo < tests/session_demo.txt     # replay a scripted menu session
```

## Sample input and output

Input script `tests/session_demo.txt` (load samples, autocomplete `an`, live demo for `anit`, exit):

```
===== Contact Autocomplete (Trie) =====
 ... menu ...
Enter your choice: 8
Loaded 30 sample contacts (30 in total).
Enter your choice: 3
Enter prefix: an
Max suggestions [10]:
Showing 4 of 4 match(es):
   1. Ananya Iyer                  9845047514
   2. Anil Reddy                   9845055433
   3. Anita Desai                  9845063352
   4. Anjali Nair                  9845071271
Enter your choice: 4
Type a name to 'type' character by character: anit
  "a"  (12 matches)
      -> Aarav Sharma
      -> Aarti Rao
      -> Aditya Verma
  "an"  (4 matches)
      -> Ananya Iyer
      -> Anil Reddy
      -> Anita Desai
  "ani"  (2 matches)
      -> Anil Reddy
      -> Anita Desai
  "anit"  (1 match)
      -> Anita Desai
```

More: `tests/session_edge.txt` (duplicate, invalid input, delete), full outputs in `results/`.

## Testing

17 test cases (4 normal, 10 edge, 3 invalid), each with expected and actual output; all pass. Edge cases covered: empty trie, one item, duplicates, a name that is a prefix of another, case differences, extra spaces, no match, suggestion limit, empty prefix, and 1,000 random inserts followed by deleting all (memory fully freed). Also checked with AddressSanitizer + UndefinedBehaviorSanitizer: no errors or leaks.

```
$ ./autocomplete --test
TC01 [Normal ] Search an existing name  ->  PASS
...
17 / 17 test cases passed.
```

## Project layout

```
src/        trie.hpp  utils.hpp  tests.hpp  benchmark.hpp  main.cpp
tests/      scripted menu sessions
results/    test and benchmark outputs
docs/       report (PDF) and screenshots
```

## Team members

- [Your Name], [Roll No.]
- [Add teammates, or delete this line if individual]
