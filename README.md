# Experiments

This folder needs to be put in the root of the Mastik repository. Git clone the Mastik repository and `cd syss_experiments` to enter it.

1. `test_l1pp_accuracy.py` tests the accuracy of the L1 Prime+Probe attack with AES, and experiments with using varying number of samples to see how many nibbles can be correctly guessed. To run it:

```bash
python3 test_l1pp_accuracy.py
```
This test can take a while to run.

2. `rdtscp-test.c` tests the overhead of the rdtscp instruction, including the min, max, median, mean, and stddev of the number of clock cycles it takes to execute the instruction. To compile and run it:

```bash
gcc -O2 -o ./rdtscp_test ./rdtscp_test.c -lm && ./rdtscp_test
```
These were run on a Linux machine and Windows machine under WSL.

3. `timing_separability_test.c` tests the timing separability of the rdtscp instruction, including the min, max, median, mean, and stddev of the number of clock cycles it takes to execute the instruction. To compile and run it:

```bash
gcc -O2 -o ./timing_separability_test ./timing_separability_test.c -lm && ./timing_separability_test
```
These were run on a Linux machine and Windows machine under WSL.# mastik-experiments
