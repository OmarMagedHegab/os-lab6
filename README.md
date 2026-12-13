# Lab 6 — CPU Scheduling

A C++ program for simulating FCFS, Round Robin, SPN, SRT, HRRN,
FB-1, FB-2i, and Aging.

## Compile

```bash
make
```

## Run

```bash
./lab6 < testcases/01a-input.txt
```

The program reads from standard input and prints the requested trace
or statistics. For Aging, the third process field is its initial priority.

## Test

```bash
./lab6 < testcases/01a-input.txt > /tmp/lab6-output.txt
diff -u testcases/01a-output.txt /tmp/lab6-output.txt
```

No differences means the test passed.

## Clean

```bash
make clean
```