# Topic 10 - IA-32 and x86-64 Address Translation

Name: [your name]   Registration no: [your number]
All parts written by: [your name] (single-member group)

## What it does
Segmentation, IA-32 two-level paging, PAE paging, x86-64 four-level paging and
a TLB with LRU replacement. Extension: TLB size vs hit ratio.

## Build and run (Ubuntu, no root needed)
    gcc -Wall -Wextra -o translate address_translation.c
    ./translate
    ./translate < test_inputs.txt

Optional web screen:
    pip install -r requirements.txt
    streamlit run app.py

## Test inputs (mode, hex address)
| Input | Expected |
|---|---|
| 1 3025 | physical 0x7025 |
| 1 3FFF | physical 0x7FFF (same page) |
| 1 100000 | segment fault |
| 1 0 | page fault |
| 2 3025 | physical 0x5ABCDE025 |
| 3 7F1234567ABC | physical 0x1A2B3CABC |

Sample output is in sample_output.txt.

## Limitations
Page faults are only reported, permission bits and large pages are not simulated.

## References
Silberschatz, Galvin, Gagne, Operating System Concepts (add edition and section).
