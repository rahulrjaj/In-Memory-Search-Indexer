# In-Memory Search Indexer (C++)

A lightweight keyword search engine that indexes text documents and returns
ranked results using **TF-IDF** scoring — a small, self-contained project
for understanding the core concepts behind search and retrieval systems
like Elasticsearch.

## Features

- **Inverted index** built on hash maps (`term -> docId -> frequency`) for
  O(1) average-case term lookups.
- **TF-IDF ranking**: term frequency (normalized by document length) times
  smoothed inverse document frequency, summed across query terms.
- Scales to **10,000+ documents** in memory (see `benchmark` mode below).
- Simple, dependency-free **CLI**: point it at a folder of `.txt` files and
  search interactively, or run a synthetic-data benchmark.

## Build

With `make` (no CMake required):

```bash
make
```

Or with CMake:

```bash
mkdir build && cd build
cmake ..
cmake --build .
```

Requires a C++17 compiler (`std::filesystem`).

## Usage

### Index a directory and search interactively

```bash
./search_indexer index sample_docs
```

```
Indexed 5 document(s). 116 unique terms.
Type a search query, ":stats" for index stats, or ":quit" to exit.

search> search index document
  1. [score 0.178423]  sample_docs/search_engines.txt
  2. [score 0.138678]  sample_docs/databases.txt
  ...
search> :stats
Index statistics
  Documents indexed : 5
  Vocabulary size   : 116 unique terms
  ...
search> :quit
```

Every `.txt` file under the given directory (recursively) is loaded and
indexed. Type any free-text query at the `search>` prompt to get the top 10
matching documents ranked by TF-IDF score. Type `:stats` for index
statistics or `:quit` / `:q` to exit.

### Benchmark on synthetic data

To demonstrate indexing/search performance at scale without needing a real
corpus, `benchmark` generates N synthetic documents from a small vocabulary,
indexes them, and times a sample search:

```bash
./search_indexer benchmark 10000
```

```
Generating 10000 synthetic documents...
  Generation time : 42 ms
  Indexing time   : 246 ms

Index statistics
  Documents indexed : 10000
  Vocabulary size   : 52 unique terms
  Total postings    : 455390 (term, doc) pairs
  Avg. doc length   : 124.715 tokens

Sample query: "distributed cache performance"
  Search time     : 9041 us
  1. [score 0.189057]  synthetic_doc_7840.txt
  ...
```

## How it works

1. **Tokenization** — text is lowercased, split on non-alphanumeric
   characters, and filtered against a small stopword list.
2. **Indexing** — each document is tokenized and its terms are inserted
   into an inverted index: `unordered_map<string, unordered_map<int,int>>`
   mapping each term to the set of documents it appears in, along with the
   in-document term frequency.
3. **Scoring** — for a query, each query term contributes
   `TF(term, doc) * IDF(term)` to a document's score, where:
   - `TF(term, doc) = count(term, doc) / length(doc)`
   - `IDF(term) = log(N / (1 + df(term))) + 1`
   (`N` = total documents, `df` = number of documents containing the term)
4. **Ranking** — documents are sorted by summed score, descending, and the
   top K are returned.

## Project layout

```
search-indexer/
├── CMakeLists.txt
├── Makefile
├── README.md
├── include/
│   └── InvertedIndex.h
├── src/
│   ├── InvertedIndex.cpp
│   └── main.cpp
└── sample_docs/           # example .txt files for trying the CLI
```

## Possible extensions

- Persist the index to disk (serialize `index_`, `docNames_`, `docLength_`).
- Phrase queries and boolean operators (AND / OR / NOT).
- BM25 scoring instead of raw TF-IDF.
- Multi-threaded indexing for large corpora.
- A simple HTTP wrapper to expose `search` as a REST endpoint.
