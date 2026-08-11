#pragma once
//
// InvertedIndex.h
//
// A lightweight in-memory inverted index supporting TF-IDF ranked search.
//

#include <string>
#include <vector>
#include <unordered_map>
#include <unordered_set>
#include <cstdint>

// A single ranked search hit.
struct SearchResult {
    int docId;
    std::string docName;
    double score;
};

class InvertedIndex {
public:
    InvertedIndex() = default;

    // Adds a document to the index. `docName` is any identifying label
    // (e.g. a file path); `content` is the raw text to be tokenized and indexed.
    // Returns the assigned document id.
    int addDocument(const std::string& docName, const std::string& content);

    // Runs a free-text query against the index and returns the top `topK`
    // documents ranked by summed TF-IDF score (descending).
    std::vector<SearchResult> search(const std::string& query, std::size_t topK = 10) const;

    // Prints summary statistics about the index (doc count, vocabulary size,
    // total postings, average document length).
    void printStats() const;

    std::size_t documentCount() const { return docNames_.size(); }
    std::size_t vocabularySize() const { return index_.size(); }

    // Exposed mainly for benchmarking / testing.
    const std::unordered_map<std::string, std::unordered_map<int, int>>& rawIndex() const {
        return index_;
    }

private:
    // Lowercases, strips punctuation, splits on whitespace, and removes
    // stopwords + single-character tokens.
    std::vector<std::string> tokenize(const std::string& text) const;

    // Inverse document frequency for a term, using the standard smoothed
    // formulation: log( N / (1 + df) ) + 1
    double idf(const std::string& term) const;

    // term -> (docId -> term frequency within that document)
    std::unordered_map<std::string, std::unordered_map<int, int>> index_;

    // docId -> original name/label
    std::unordered_map<int, std::string> docNames_;

    // docId -> total token count in that document (for TF normalization)
    std::unordered_map<int, int> docLength_;

    int nextDocId_ = 0;

    static const std::unordered_set<std::string> stopwords_;
};
