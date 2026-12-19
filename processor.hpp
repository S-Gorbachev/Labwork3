#pragma once
#include <string>
#include <vector>
#include <cstdint>

using namespace std;

struct Chunk {
    uint64_t index;
    string data;
};

struct Result {
    uint64_t index;
    string processed;
};

enum class Mode {
    UpperCase,
    CountWords,
    RegexSearch,
    RegexReplace
};

struct Options {
    Mode mode = Mode::UpperCase;
    string pattern;
    string replacement;
};

string processChunk(const string& data, const Options& options);

bool runPipeline(const string& inputFile,
    const string& outputFile,
    const Options& options,
    size_t chunkSize = 64 * 1024,
    size_t numWorkers = 4,
    size_t maxQueueSize = 16);