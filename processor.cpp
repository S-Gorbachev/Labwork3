#include "processor.hpp"
#include "blocking_queue.hpp"

#include <fstream>
#include <thread>
#include <iostream>
#include <map>
#include <regex>
#include <cctype>

using namespace std;

static string modeUpperCase(const string& data) {
    string out = data;
    for (char& c : out)
        c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    return out;
}

static string modeCountWords(const string& data) {
    size_t count = 0;
    bool inWord = false;
    for (unsigned char c : data) {
        bool isSpace = isspace(c);
        if (!isSpace && !inWord) { ++count; inWord = true; }
        else if (isSpace) { inWord = false; }
    }
    return to_string(count);
}

static string modeRegexSearch(const string& data,
    const string& pattern)
{
    regex re(pattern);
    string out;
    auto begin = sregex_iterator(data.begin(), data.end(), re);
    auto end = sregex_iterator();
    for (auto it = begin; it != end; ++it) {
        out += it->str();
        out += '\n';
    }
    return out;
}

static string modeRegexReplace(const string& data,
    const string& pattern,
    const string& replacement)
{
    regex re(pattern);
    return regex_replace(data, re, replacement);
}

string processChunk(const string& data, const Options& o) {
    switch (o.mode) {
    case Mode::UpperCase:    return modeUpperCase(data);
    case Mode::CountWords:   return modeCountWords(data);
    case Mode::RegexSearch:  return modeRegexSearch(data, o.pattern);
    case Mode::RegexReplace: return modeRegexReplace(data, o.pattern, o.replacement);
    }
    return data;
}

bool runPipeline(const string& inputFile,
    const string& outputFile,
    const Options& options,
    size_t chunkSize,
    size_t numWorkers,
    size_t maxQueueSize)
{
    ifstream in(inputFile, ios::binary);
    if (!in) { cerr << "Cannot open input: " << inputFile << "\n"; return false; }

    ofstream out(outputFile, ios::binary);
    if (!out) { cerr << "Cannot open output: " << outputFile << "\n"; return false; }

    BlockingQueue<Chunk>  chunkQueue(maxQueueSize);
    BlockingQueue<Result> resultQueue(maxQueueSize);

    thread producer([&]() {
        string buffer(chunkSize, '\0');
        uint64_t idx = 0;

        while (in) {
            in.read(buffer.data(), static_cast<streamsize>(chunkSize));
            streamsize got = in.gcount();
            if (got <= 0) break;

            Chunk c;
            c.index = idx++;
            c.data.assign(buffer.data(), static_cast<size_t>(got));
            chunkQueue.push(move(c));
        }
        chunkQueue.close();
        });

    vector<thread> workers;
    workers.reserve(numWorkers);
    for (size_t i = 0; i < numWorkers; ++i) {
        workers.emplace_back([&]() {
            while (true) {
                auto opt = chunkQueue.pop();
                if (!opt) break;

                Chunk c = move(*opt);
                Result r;
                r.index = c.index;
                r.processed = processChunk(c.data, options);
                resultQueue.push(move(r));
            }
            });
    }

    thread collector([&]() {
        if (options.mode == Mode::CountWords) {
            uint64_t total = 0;
            while (true) {
                auto opt = resultQueue.pop();
                if (!opt) break;
                try { total += stoull(opt->processed); }
                catch (...) {}
            }
            out << total << "\n";
            return;
        }

        map<uint64_t, string> buffer;
        uint64_t nextExpected = 0;

        while (true) {
            auto opt = resultQueue.pop();
            if (!opt) break;

            Result r = move(*opt);
            buffer.emplace(r.index, move(r.processed));

            while (true) {
                auto it = buffer.find(nextExpected);
                if (it == buffer.end()) break;
                out.write(it->second.data(),
                    static_cast<streamsize>(it->second.size()));
                buffer.erase(it);
                ++nextExpected;
            }
        }
        for (auto& kv : buffer)
            out.write(kv.second.data(),
                static_cast<streamsize>(kv.second.size()));
        });

    producer.join();
    for (auto& t : workers) t.join();
    resultQueue.close();
    collector.join();

    out.flush();
    return true;
}