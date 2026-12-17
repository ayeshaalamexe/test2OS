/* Topic 10: IA-32 and x86-64 Address Translation Simulator
 * Build: gcc -Wall -Wextra -o translate address_translation.c
 * Run:   ./translate                                              */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define TLB_MAX 16

/* The three paging modes differ only in number of levels and bits per level */
const char *name[3]  = {"IA-32", "PAE", "x86-64"};
const int levels[3]  = {2, 3, 4};
const int bits[3][4] = {{10, 10}, {2, 9, 9}, {9, 9, 9, 9}};

/* One page table. Upper levels use next[], the last level uses frame[] */
typedef struct Table {
    struct Table *next[1024];
    uint64_t frame[1024];
    int present[1024];
} Table;

Table *root[3];                 /* top-level table of each mode */

typedef struct { int valid, mode; uint64_t page, frame; int used; } TLB;
TLB tlb[TLB_MAX];
int tlb_size = 4, timer = 0, hits = 0, misses = 0;

/* Segment: logical offset is checked against limit, then base is added */
const uint32_t SEG_BASE = 0x00400000, SEG_LIMIT = 0x000FFFFF;

/* Which entry of the table to use at this level */
int table_index(int m, uint64_t va, int level) {
    int shift = 12;             /* lowest 12 bits are the offset */
    for (int i = level + 1; i < levels[m]; i++) shift += bits[m][i];
    return (va >> shift) & ((1 << bits[m][level]) - 1);
}

/* Add one page to the page tables, creating tables when needed */
void map_page(int m, uint64_t va, uint64_t frame) {
    if (!root[m]) root[m] = calloc(1, sizeof(Table));
    Table *t = root[m];
    for (int l = 0; l < levels[m] - 1; l++) {
        int i = table_index(m, va, l);
        if (!t->present[i]) {
            t->next[i] = calloc(1, sizeof(Table));
            t->present[i] = 1;
        }
        t = t->next[i];
    }
    int i = table_index(m, va, levels[m] - 1);
    t->frame[i] = frame;
    t->present[i] = 1;
}

/* Walk the tables level by level. Returns 0 on a page fault */
int page_walk(int m, uint64_t va, uint64_t *frame) {
    Table *t = root[m];
    for (int l = 0; l < levels[m]; l++) {
        int i = table_index(m, va, l);
        printf("  Level %d index = %d\n", l + 1, i);
        if (!t->present[i]) {
            printf("  PAGE FAULT at level %d\n", l + 1);
            return 0;
        }
        if (l == levels[m] - 1) *frame = t->frame[i];
        else t = t->next[i];
    }
    return 1;
}

/* TLB first; on a miss walk the tables and save the result (LRU) */
void paging(int m, uint64_t va) {
    uint64_t page = va >> 12, offset = va & 0xFFF, frame;

    for (int i = 0; i < tlb_size; i++) {
        if (tlb[i].valid && tlb[i].mode == m && tlb[i].page == page) {
            hits++;
            tlb[i].used = ++timer;
            printf("  TLB HIT\n  Physical address = 0x%llX\n",
                   (unsigned long long)(tlb[i].frame * 4096 + offset));
            return;
        }
    }
    misses++;
    printf("  TLB MISS\n");
    if (!page_walk(m, va, &frame)) return;

    int v = 0;                  /* empty slot, else least recently used */
    for (int i = 0; i < tlb_size; i++) {
        if (!tlb[i].valid) { v = i; break; }
        if (tlb[i].used < tlb[v].used) v = i;
    }
    tlb[v] = (TLB){1, m, page, frame, ++timer};
    printf("  Physical address = 0x%llX\n",
           (unsigned long long)(frame * 4096 + offset));
}

/* Full translation: segmentation (IA-32, PAE) and then paging */
void translate(int m, uint64_t addr) {
    printf("\n[%s] address 0x%llX\n", name[m], (unsigned long long)addr);
    if (m < 2) {
        if (addr > SEG_LIMIT) {
            printf("  SEGMENT FAULT: offset is above the limit\n");
            return;
        }
        addr += SEG_BASE;
        printf("  Linear address = 0x%llX\n", (unsigned long long)addr);
    } else {
        addr &= 0xFFFFFFFFFFFFULL;   /* x86-64 uses 48 bits, flat segment */
    }
    paging(m, addr);
}

/* Extension: how TLB size changes the hit ratio */
void experiment(void) {
    printf("\nTLB size experiment (8 pages used again and again)\n");
    for (int size = 2; size <= TLB_MAX; size *= 2) {
        tlb_size = size;
        for (int i = 0; i < TLB_MAX; i++) tlb[i].valid = 0;
        int hit = 0;
        for (int n = 0; n < 80; n++) {
            uint64_t page = (n % 4 == 3) ? n / 4 % 8 : n % 3;
            int found = 0, v = 0;
            for (int i = 0; i < size; i++)
                if (tlb[i].valid && tlb[i].page == page) { found = 1; v = i; }
            if (found) hit++;
            else for (int i = 0; i < size; i++) {
                if (!tlb[i].valid) { v = i; break; }
                if (tlb[i].used < tlb[v].used) v = i;
            }
            tlb[v] = (TLB){1, 0, page, 0, ++timer};
        }
        printf("  TLB size %2d -> hit ratio %.1f%%\n", size, hit * 100.0 / 80);
    }
    tlb_size = 4;
    for (int i = 0; i < TLB_MAX; i++) tlb[i].valid = 0;
}

int main(void) {
    /* page tables: virtual (linear) address -> frame number */
    map_page(0, 0x00403000, 7);
    map_page(1, 0x00403000, 0x5ABCDE);          /* frame above 4 GB */
    map_page(2, 0x00007F1234567000ULL, 0x1A2B3C);

    printf("===== Worked examples =====");
    translate(0, 0x3025);              /* miss            */
    translate(0, 0x3FFF);              /* hit, same page  */
    translate(0, 0x100000);            /* segment fault   */
    translate(0, 0x0000);              /* page fault      */
    translate(1, 0x3025);              /* PAE miss        */
    translate(1, 0x3026);              /* PAE hit         */
    translate(2, 0x00007F1234567ABCULL);
    translate(2, 0x00007F1234567DEFULL);
    translate(2, 0x00007F9999999000ULL);        /* page fault */
    printf("\nTLB hits = %d, misses = %d\n", hits, misses);
    experiment();

    /* Live demo: the user types a mode and an address */
    int mode;
    unsigned long long a;
    printf("\nEnter mode (1=IA-32, 2=PAE, 3=x86-64) and hex address, 0 to exit: ");
    while (scanf("%d", &mode) == 1 && mode >= 1 && mode <= 3 && scanf("%llx", &a) == 1) {
        translate(mode - 1, a);
        printf("\nEnter mode and hex address, 0 to exit: ");
    }
    printf("\n");
    return 0;
}
