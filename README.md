### Usage:
  ./lab3_parallel mode input output [options...]

### Modes:
  upper                      - uppercase text
  count                      - count words
  regex-search <PAT>         - print all regex matches
  regex-replace <PAT> <REPL> - replace regex matches

### Common options:
  --chunk <N>   chunk size in bytes (default 65536)
  --workers <N> number of worker threads

### Test preparation
dd if=/dev/urandom of=data.txt bs=1K count=50
