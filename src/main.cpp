//
// main.cpp
//
// Self-contained CLI for the in-memory search indexer.
//
// Usage:
//   search_indexer index <directory>      Index all .txt files in a
//                                          directory, then drop into an
//                                          interactive search prompt.
//
//   search_indexer benchmark <numDocs>    Generate `numDocs` synthetic
//                                          documents in memory, index them,
//                                          and report timing + a sample
//                                          query, to demonstrate scaling
//                                          to 10,000+ documents.
//
// Interactive prompt commands (after `index`):
//   <query text>     run a TF-IDF ranked search
//   :stats           print index statistics
//   :quit / :q       exit
//

#include "InvertedIndex.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <string>

namespace fs = std::filesystem;

static void printUsage(const char* progName) {
    std::cout << "In-Memory Search Indexer (TF-IDF, inverted index)\n\n"
              << "Usage:\n"
              << "  " << progName << " index <directory>     Index .txt files and search interactively\n"
              << "  " << progName << " benchmark <numDocs>    Benchmark indexing/search on synthetic data\n";
}

// Loads every .txt file under `dir` (recursively) into the index.
// Returns the number of files indexed.
static std::size_t indexDirectory(InvertedIndex& idx, const fs::path& dir) {
    std::size_t count = 0;
    for (const auto& entry : fs::recursive_directory_iterator(dir)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().extension() != ".txt") continue;

        std::ifstream file(entry.path());
        if (!file) {
            std::cerr << "Warning: could not open " << entry.path() << "\n";
            continue;
        }

        std::stringstream buffer;
        buffer << file.rdbuf();
        idx.addDocument(entry.path().string(), buffer.str());
        ++count;
    }
    return count;
}

static void runSearchRepl(InvertedIndex& idx) {
    std::cout << "\nIndexed " << idx.documentCount() << " document(s). "
              << idx.vocabularySize() << " unique terms.\n";
    std::cout << "Type a search query, \":stats\" for index stats, or \":quit\" to exit.\n\n";

    std::string line;
    while (true) {
        std::cout << "search> ";
        if (!std::getline(std::cin, line)) break;

        if (line.empty()) continue;
        if (line == ":quit" || line == ":q") break;
        if (line == ":stats") {
            idx.printStats();
            continue;
        }

        auto results = idx.search(line, 10);
        if (results.empty()) {
            std::cout << "  (no matches)\n";
            continue;
        }

        int rank = 1;
        for (const auto& r : results) {
            std::cout << "  " << rank++ << ". [score " << r.score << "]  " << r.docName << "\n";
        }
    }
}

// --- Benchmark mode -------------------------------------------------------

static const std::vector<std::string> kVocabulary = {
    "search", "index", "engine", "query", "document", "term", "relevance",
    "score", "rank", "algorithm", "database", "system", "network", "server",
    "client", "request", "response", "data", "structure", "hash", "map",
    "vector", "graph", "tree", "cache", "memory", "disk", "storage", "cloud",
    "compute", "process", "thread", "concurrency", "performance", "latency",
    "throughput", "scalability", "distributed", "cluster", "shard",
    "replication", "consistency", "availability", "partition", "load",
    "balancer", "api", "protocol", "packet", "stream", "batch", "pipeline"
};

static std::string generateSyntheticDocument(std::mt19937& rng, int wordCount) {
    std::uniform_int_distribution<std::size_t> dist(0, kVocabulary.size() - 1);
    std::string doc;
    doc.reserve(wordCount * 7);
    for (int i = 0; i < wordCount; ++i) {
        doc += kVocabulary[dist(rng)];
        doc += ' ';
    }
    return doc;
}

static void runBenchmark(int numDocs) {
    std::cout << "Generating " << numDocs << " synthetic documents...\n";

    std::mt19937 rng(42); // fixed seed for reproducibility
    std::uniform_int_distribution<int> lenDist(50, 200);

    InvertedIndex idx;

    const auto genStart = std::chrono::steady_clock::now();
    std::vector<std::string> docs;
    docs.reserve(numDocs);
    for (int i = 0; i < numDocs; ++i) {
        docs.push_back(generateSyntheticDocument(rng, lenDist(rng)));
    }
    const auto genEnd = std::chrono::steady_clock::now();

    const auto indexStart = std::chrono::steady_clock::now();
    for (int i = 0; i < numDocs; ++i) {
        idx.addDocument("synthetic_doc_" + std::to_string(i) + ".txt", docs[i]);
    }
    const auto indexEnd = std::chrono::steady_clock::now();

    const auto genMs = std::chrono::duration_cast<std::chrono::milliseconds>(genEnd - genStart).count();
    const auto indexMs = std::chrono::duration_cast<std::chrono::milliseconds>(indexEnd - indexStart).count();

    std::cout << "  Generation time : " << genMs << " ms\n";
    std::cout << "  Indexing time   : " << indexMs << " ms\n\n";

    idx.printStats();

    const std::string sampleQuery = "distributed cache performance";
    std::cout << "\nSample query: \"" << sampleQuery << "\"\n";

    const auto searchStart = std::chrono::steady_clock::now();
    auto results = idx.search(sampleQuery, 5);
    const auto searchEnd = std::chrono::steady_clock::now();
    const auto searchUs = std::chrono::duration_cast<std::chrono::microseconds>(searchEnd - searchStart).count();

    std::cout << "  Search time     : " << searchUs << " us\n";
    int rank = 1;
    for (const auto& r : results) {
        std::cout << "  " << rank++ << ". [score " << r.score << "]  " << r.docName << "\n";
    }
}

// --- main ------------------------------------------------------------------

int main(int argc, char** argv) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    const std::string command = argv[1];

    if (command == "index") {
        if (argc < 3) {
            std::cerr << "Error: 'index' requires a directory path.\n";
            printUsage(argv[0]);
            return 1;
        }

        fs::path dir(argv[2]);
        if (!fs::exists(dir) || !fs::is_directory(dir)) {
            std::cerr << "Error: '" << dir << "' is not a valid directory.\n";
            return 1;
        }

        InvertedIndex idx;
        std::size_t count = indexDirectory(idx, dir);
        if (count == 0) {
            std::cout << "No .txt files found under " << dir << ".\n";
            return 0;
        }

        runSearchRepl(idx);
        return 0;
    }

    if (command == "benchmark") {
        int numDocs = 10000;
        if (argc >= 3) {
            try {
                numDocs = std::stoi(argv[2]);
            } catch (...) {
                std::cerr << "Error: invalid document count '" << argv[2] << "'.\n";
                return 1;
            }
        }
        runBenchmark(numDocs);
        return 0;
    }

    printUsage(argv[0]);
    return 1;
}
