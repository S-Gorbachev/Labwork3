#include "processor.hpp"
#include <iostream>
#include <string>
#include <thread>
#include <algorithm>

using namespace std;

static void printUsage(const char* prog) {
    cout <<
        "Usage:\n"
        "  " << prog << " <mode> <input> <output> [options...]\n\n"
        "Modes:\n"
        "  upper                      - uppercase text\n"
        "  count                      - count words\n"
        "  regex-search <PAT>         - print all regex matches\n"
        "  regex-replace <PAT> <REPL> - replace regex matches\n\n"
        "Common options:\n"
        "  --chunk <N>   chunk size in bytes (default 65536)\n"
        "  --workers <N> number of worker threads\n";
}

int main(int argc, char** argv) {
    if (argc < 4) { printUsage(argv[0]); return 1; }

    string modeStr = argv[1];
    string inFile = argv[2];
    string outFile = argv[3];

    Options opt;
    int idx = 4;

    if (modeStr == "upper") {
        opt.mode = Mode::UpperCase;
    }
    else if (modeStr == "count") {
        opt.mode = Mode::CountWords;
    }
    else if (modeStr == "regex-search") {
        if (idx >= argc) { cerr << "Missing PAT\n"; return 1; }
        opt.mode = Mode::RegexSearch;
        opt.pattern = argv[idx++];
    }
    else if (modeStr == "regex-replace") {
        if (idx + 1 >= argc) { cerr << "Missing PAT/REPL\n"; return 1; }
        opt.mode = Mode::RegexReplace;
        opt.pattern = argv[idx++];
        opt.replacement = argv[idx++];
    }
    else {
        cerr << "Unknown mode: " << modeStr << "\n";
        printUsage(argv[0]);
        return 1;
    }

    size_t chunkSize = 64 * 1024;
    size_t numWorkers = max<size_t>(1, thread::hardware_concurrency());

    for (; idx < argc; ++idx) {
        string arg = argv[idx];
        if (arg == "--chunk" && idx + 1 < argc) {
            chunkSize = stoull(argv[++idx]);
        }
        else if (arg == "--workers" && idx + 1 < argc) {
            numWorkers = stoull(argv[++idx]);
        }
        else {
            cerr << "Unknown option: " << arg << "\n";
            return 1;
        }
    }

    cout << "Mode    : " << modeStr << "\n"
        << "Input   : " << inFile << "\n"
        << "Output  : " << outFile << "\n"
        << "Chunk   : " << chunkSize << " bytes\n"
        << "Workers : " << numWorkers << "\n";

    if (!runPipeline(inFile, outFile, opt, chunkSize, numWorkers)) {
        cerr << "Pipeline failed.\n";
        return 2;
    }
    cout << "Done.\n";
    return 0;
}