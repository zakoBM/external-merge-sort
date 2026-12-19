# External Merge Sort

C++ implementation of external merge sorting using large memory buffers and simulated block-based disk I/O. It sorts student records by their overall grade average, with student ID as the tie-breaker.

Developed as a university Database Structures coursework project in 2025.

## Features

- Initial sorted run generation using a configurable number of memory buffers.
- Multiway merging using a min-heap (`std::priority_queue`) and buffered input/output tapes.
- Binary record serialization and simulated page reads and writes (64 records per page).
- Input from a text file, keyboard or seeded random record generator.
- Intermediate run inspection, I/O statistics, theoretical cost estimates and text export.

## Build and run

The project uses the C++ standard library and runs on Windows. The console messages are in Polish.

### Visual Studio 2022

Open [SBD_proj1.sln](SBD_proj1.sln) with the Desktop development with C++ workload and build the Release / x64 configuration. From the repository directory, use the following command.

```powershell
.\x64\Release\SBD_proj1.exe g 1024 10
```

### MinGW-w64 / GCC

With `g++` available on PATH, run the following commands in PowerShell from the repository directory.

```powershell
New-Item -ItemType Directory -Force build
g++ -std=c++17 src/main.cpp src/BlockFile.cpp src/BufferedTape.cpp -o build/external-merge-sort.exe
.\build\external-merge-sort.exe g 1024 10
```

For the 1,024-record example using ten buffers, the program creates two initial runs and performs one merge pass (32 page reads and 32 page writes).

## Usage

| Arguments | Action |
| --- | --- |
| `h` | Show available arguments |
| `g <count> <buffers>` | Generate records and sort |
| `f <file> <buffers>` | Load records from a text file and sort |
| `k <count> <buffers>` | Enter records manually and sort |

Use at least one record and three buffers. Each sorting command accepts two optional `y` flags for displaying the input and final result, and displaying intermediate merge stages, respectively.

```powershell
.\build\external-merge-sort.exe f examples/students.txt 3 y y
```

Each input line contains the student ID, a name without spaces (up to 31 characters), and five yearly grade averages.

```text
1 Student_1 4.5 4.0 5.0 4.0 4.5
2 Student_2 3.0 3.5 3.0 3.5 3.0
```

The sorted records are written to `result.txt`. The demo file contains five fictitious records and produces the ID order 2, 3, 5, 1, 4. The program creates binary working files in the current directory and overwrites `input.bin` and `result.txt` on successive runs.

## How it works

1. **Run generation.** Read up to `n × 64` records into memory, sort them, and write each sorted run to a binary file.
2. **Multiway merge.** Merge up to `n - 1` runs at a time using one input buffer per run, a heap containing the next candidate from each run, and an output buffer.
3. **Repeat** until a single sorted run remains.

`BlockFile` handles page-level I/O and counters. `BufferedTape` handles buffered sequential record access, while `Student` defines the record representation and ordering.

## Experimental results

The original experiment used ten buffers and input sizes from 128 to 262,144 records. These are selected measurements recorded in the coursework report.

| Records | Merge passes | Total page reads + writes |
| ---: | ---: | ---: |
| 128 | 0 | 4 |
| 1,024 | 1 | 64 |
| 8,192 | 2 | 768 |
| 65,536 | 3 | 8,192 |
| 262,144 | 3 | 32,676 |

![Measured and theoretical block I/O cost from the original report](docs/Wykres1.png)

The experiment illustrates the relationship between input size, buffer capacity and the number of merge passes. The theoretical summary in the published code uses rounded page counts and a full-pass I/O estimate (assuming all pages are read and written in each pass). A run carried over without merging can reduce the measured I/O. The original report also presents an approximate logarithmic cost model.

[Full coursework report (PDF, Polish)](docs/report.pdf) · [LaTeX source](docs/report.tex)
