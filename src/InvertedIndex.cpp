#include "InvertedIndex.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iostream>
#include <sstream>

// A small default stopword list. Kept intentionally short — the goal is to
// cut obvious noise (the/a/of/etc.) without over-filtering short queries.
const std::unordered_set<std::string> InvertedIndex::stopwords_ = {
    "a", "an", "the", "and", "or", "but", "if", "then", "is", "are", "was",
    "were", "be", "been", "being", "of", "in", "on", "at", "to", "for",
    "with", "as", "by", "it", "this", "that", "these", "those", "from",
    "into", "than", "so", "such", "not", "no", "do", "does", "did",
    "will", "would", "can", "could", "should"
};

std::vector<std::string> InvertedIndex::tokenize(const std::string& text) const {
    std::vector<std::string> tokens;
    std::string current;
    current.reserve(16);

    auto flush = [&]() {
        if (current.empty()) return;
        if (current.size() > 1 && stopwords_.find(current) == stopwords_.end()) {
            tokens.push_back(current);
        }
        current.clear();
    };

    for (unsigned char ch : text) {
        if (std::isalnum(ch)) {
            current.push_back(static_cast<char>(std::tolower(ch)));
        } else {
            flush();
        }
    }
    flush();

    return tokens;
}

int InvertedIndex::addDocument(const std::string& docName, const std::string& content) {
    const int docId = nextDocId_++;
    docNames_[docId] = docName;

    std::vector<std::string> tokens = tokenize(content);
    docLength_[docId] = static_cast<int>(tokens.size());

    for (const std::string& term : tokens) {
        index_[term][docId] += 1;
    }

    return docId;
}

double InvertedIndex::idf(const std::string& term) const {
    auto it = index_.find(term);
    const int df = (it == index_.end()) ? 0 : static_cast<int>(it->second.size());
    const double N = static_cast<double>(std::max<std::size_t>(docNames_.size(), 1));
    // Smoothed IDF: guarantees a positive weight even for terms that appear
    // in every document, and avoids division by zero for unseen terms.
    return std::log(N / (1.0 + df)) + 1.0;
}

std::vector<SearchResult> InvertedIndex::search(const std::string& query, std::size_t topK) const {
    std::vector<std::string> queryTerms = tokenize(query);

    // docId -> accumulated TF-IDF score
    std::unordered_map<int, double> scores;

    for (const std::string& term : queryTerms) {
        auto postingsIt = index_.find(term);
        if (postingsIt == index_.end()) continue; // term not in corpus

        const double termIdf = idf(term);

        for (const auto& [docId, freqInDoc] : postingsIt->second) {
            const int docLen = std::max(1, docLength_.at(docId));
            const double tf = static_cast<double>(freqInDoc) / static_cast<double>(docLen);
            scores[docId] += tf * termIdf;
        }
    }

    std::vector<SearchResult> results;
    results.reserve(scores.size());
    for (const auto& [docId, score] : scores) {
        results.push_back({docId, docNames_.at(docId), score});
    }

    std::sort(results.begin(), results.end(), [](const SearchResult& a, const SearchResult& b) {
        if (a.score != b.score) return a.score > b.score;
        return a.docId < b.docId; // stable tie-break
    });

    if (results.size() > topK) {
        results.resize(topK);
    }

    return results;
}

void InvertedIndex::printStats() const {
    std::size_t totalPostings = 0;
    for (const auto& [term, postings] : index_) {
        totalPostings += postings.size();
    }

    long long totalTokens = 0;
    for (const auto& [docId, len] : docLength_) {
        totalTokens += len;
    }

    const double avgLen = docNames_.empty()
        ? 0.0
        : static_cast<double>(totalTokens) / static_cast<double>(docNames_.size());

    std::cout << "Index statistics\n";
    std::cout << "  Documents indexed : " << docNames_.size() << "\n";
    std::cout << "  Vocabulary size   : " << index_.size() << " unique terms\n";
    std::cout << "  Total postings    : " << totalPostings << " (term, doc) pairs\n";
    std::cout << "  Avg. doc length   : " << avgLen << " tokens\n";
}
