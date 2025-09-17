/*
 * MIT License
 * Copyright (c) [2024-2025] ARM-software
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 */

/*
 * Performance Monitoring accessing PMUV3 counters
 * Author: Gayathri  Narayana Yegna Narayanan (gayathrinarayana.yegnanarayanan@arm.com)
 * Description: This plugin initializes performance monitoring for specific hardware events grouped into 15 bundles, reads cycle counts and cleans up the resources after that. 
 */

#include "pmuv3_plugin_bundle.h"

int tests_failed;
int tests_verbose;
struct PerfData *perf_data;
struct CountData count_data;
struct perf_thread_map *global_threads;
int num_bundles;
uint64_t num_events; 
int *event_values = NULL;
char **event_names=NULL;

uint64_t start_0,start_1,start_2,start_3,start_4,start_5,start_6,start_7;
uint64_t end_0,end_1,end_2,end_3,end_4,end_5,end_6,end_7;

bundles bundle0[] = {
    {"CPU_CYCLES", 0x11},
    {"L1D_TLB_REFILL", 0x05},
    {"L1D_TLB", 0x25},
    {"L2D_TLB_REFILL", 0x2D},
    {"L2D_TLB", 0x2F},
    {"DTLB_WALK", 0x34}
};

bundles bundle1[] = {
    {"CPU_CYCLES", 0x11},
    {"L2D_TLB_REFILL_RD", 0x5C},
    {"L2D_TLB_REFILL_WR", 0x5D},
    {"L2D_TLB_RD", 0x5E},
    {"L2D_TLB_WR", 0x5F}
};

bundles bundle2[] = {
    {"CPU_CYCLES", 0x11},
    {"MEM_ACCESS", 0x13},
    {"BUS_ACCESS", 0x19},
    {"MEMORY_ERROR", 0x1A}
};

bundles bundle3[] = {
    {"CPU_CYCLES", 0x11},
    {"BR_MIS_PRED", 0x10},
    {"BR_PRED", 0x12},
    {"BR_RETIRED", 0x21},
    {"BR_MIS_PRED_RETIRED", 0x22},
    {"BR_IMMED_SPEC", 0x78},
    {"BR_INDIRECT_SPEC", 0x7A}
};

bundles bundle4[] = {
    {"CPU_CYCLES", 0x11},
    {"STALL_FRONTEND", 0x23},
    {"STALL_BACKEND", 0x24}
};

bundles bundle5[] = {
    {"CPU_CYCLES", 0x11},
    {"L1I_CACHE_REFILL", 0x01},
    {"L1I_CACHE", 0x14}
};

bundles bundle6[] = {
    {"CPU_CYCLES", 0x11},
    {"L1D_CACHE_REFILL", 0x03},
    {"L1D_CACHE", 0x04},
    {"L2D_CACHE", 0x16},
    {"L2D_CACHE_REFILL", 0x17},
    {"L3D_CACHE_REFILL", 0x2A},
    {"L3D_CACHE", 0x2B},
};

bundles bundle7[] = {
    {"CPU_CYCLES", 0x11},
    {"L1I_TLB_REFILL", 0x02},
    {"L1I_TLB", 0x26},
    {"ITLB_WALK", 0x35}
};

bundles bundle8[] = {
    {"CPU_CYCLES", 0x11},
    {"INST_RETIRED", 0x08},
    {"INST_SPEC", 0x1B},
    {"EXC_TAKEN", 0x09},
    {"ST_SPEC", 0x71},
    {"ASE_SPEC", 0x74},
    {"PC_WRITE_SPEC", 0x76}
};

bundles bundle9[] = {
    {"CPU_CYCLES", 0x11},
    {"BR_RETURN_SPEC", 0x79},
    {"BR_IMMED_SPEC", 0x78},
    {"BR_INDIRECT_SPEC", 0x7A},
    {"INST_SPEC", 0x1B},
    {"LD_SPEC", 0x70},
    {"DSB_SPEC", 0x7D},
};

bundles bundle10[] = {
    {"CPU_CYCLES", 0x11},
    {"L1D_TLB_REFILL_RD", 0x4C},
    {"L1D_TLB_REFILL_WR", 0x4D},
    {"L1D_TLB_RD", 0x4E},
    {"L1D_TLB_WR", 0x4F}
};

bundles bundle11[] = {
    {"CPU_CYCLES", 0x11},
    {"INST_RETIRED", 0x08},
    {"LL_CACHE_MISS_RD", 0x37},
    {"L1D_CACHE_REFILL", 0x03},
    {"ITLB_WALK", 0x35},
    {"L1I_CACHE_REFILL", 0x01},
};

bundles bundle12[] = {
    {"CPU_CYCLES", 0x11},
    {"INST_RETIRED", 0x08},
    {"DTLB_WALK", 0x34},
    {"BR_MIS_PRED_RETIRED", 0x22},
    {"L2D_CACHE_REFILL", 0x17}
};

bundles bundle13[] = {
    {"CPU_CYCLES", 0x11},
    {"L1D_CACHE_REFILL_OUTER", 0x45},
    {"L1D_CACHE_REFILL", 0x03},
    {"L1D_CACHE_REFILL_RD", 0x42},
    {"L1D_CACHE_RD", 0x40},
    {"L1D_CACHE_REFILL_WR", 0x43},
    {"L1D_CACHE_WR", 0x41}
};

bundles bundle14[] = {
    {"CPU_CYCLES", 0x11},
    {"CRYPTO_SPEC", 0x77},
    {"ISB_SPEC", 0x7C},
    {"DP_SPEC", 0x73},
    {"DMB_SPEC", 0x7E},
    {"VFP_SPEC", 0x75},
    {"INST_SPEC", 0x1B}
};


__thread struct PMUv3_Bundle_Data thread_event_counts[PMU_RING_SLOTS];
__thread int g_pmu_tix = -1;                                      // cached thread idx
__thread struct perf_event_mmap_page **g_pmu_pc_row = NULL;       // row start in perf_data->pc

uint64_t global_index = 0;
uint64_t get_next_index(void) {
    return global_index++;
}

#if 1
int custom_print(enum libperf_print_level level,
        const char *fmt, va_list ap)
{
    //return 0;
    return vfprintf(stderr, fmt, ap);
}
#endif

static inline pid_t gettid_safe(void){ return (pid_t)syscall(SYS_gettid); }

static inline int thread_idx_from_tid(const struct perf_thread_map *tm, pid_t tid){
    int n = perf_thread_map__nr((struct perf_thread_map*)tm);
    for (int i = 0; i < n; i++)
        if (perf_thread_map__pid((struct perf_thread_map*)tm, i) == tid)
            return i;
    return -1;
}

// API: register the calling thread (one-time; tiny syscall here, not in hot path)
int pmuv3_register_current_thread(void) {
    if (!perf_data || !perf_data->threads || !perf_data->pc) return -1;

    pid_t tid = (pid_t)syscall(SYS_gettid);                // one-time syscall
    int   tix = thread_idx_from_tid(perf_data->threads, tid);
    if (tix < 0 || tix >= perf_data->nthreads) return -1;

    g_pmu_tix = tix;
    // Point to this thread’s row in the flat [nthreads * num_events] matrix
    g_pmu_pc_row = &perf_data->pc[(size_t)tix * (size_t)num_events];

    return 0;
}

static inline int pmu_snapshot_fast(struct perf_event_mmap_page *pc,
                                    uint64_t *val, uint64_t *ena, uint64_t *run)
{
#if !defined(__aarch64__)
    (void)pc; (void)val; (void)ena; (void)run;
    return -1;
#else
    if (!pc || !pc->cap_user_rdpmc) return -1;
    uint32_t seq, idx;
    uint64_t offset, regv = 0, te, tr;
    uint16_t width;
    do {
        seq = pc->lock;
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        idx    = pc->index;
        offset = pc->offset;
        width  = pc->pmc_width;
        te     = pc->time_enabled;
        tr     = pc->time_running;
        if (idx) {
            uint32_t pmc_idx = idx - 1;
            if (pmc_idx == 31) {
                asm volatile("mrs %x0, pmccntr_el0" : "=r"(regv));
            } else {
                asm volatile("msr pmselr_el0, %x0" : : "r"((uint64_t)pmc_idx));
                asm volatile("mrs %x0, pmxevcntr_el0" : "=r"(regv));
            }
            asm volatile("isb");
            if (width < 64) regv &= ((1ULL << width) - 1);
        }
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
    } while (pc->lock != seq);
    if (val) *val = offset + regv;
    if (ena) *ena = te;
    if (run) *run = tr;
    return 0;
#endif
}

/* ---- build a perf_thread_map of all current threads in this process ---- */
static struct perf_thread_map* build_self_thread_map(void) {
    DIR *d = opendir("/proc/self/task");
    if (!d) return NULL;

    size_t cap = 16, n = 0;
    pid_t *tids = (pid_t*)malloc(cap * sizeof(pid_t));
    if (!tids) { closedir(d); return NULL; }

    struct dirent *de;
    while ((de = readdir(d))) {
        if (!isdigit((unsigned char)de->d_name[0])) continue;
        pid_t tid = (pid_t)strtol(de->d_name, NULL, 10);
        if (n == cap) {
            cap *= 2;
            pid_t *tmp = (pid_t*)realloc(tids, cap * sizeof(pid_t));
            if (!tmp) { free(tids); closedir(d); return NULL; }
            tids = tmp;
        }
        tids[n++] = tid;
    }
    closedir(d);

    struct perf_thread_map *tm = perf_thread_map__new_array((int)n, tids);
    free(tids);
    return tm;
}

int pmu_counter_read(int events[]) {
    if (num_events == 0) return -1;

    perf_data = calloc(1, sizeof *perf_data);
    if (!perf_data) return -1;

    // build a thread map for all current threads
    struct perf_thread_map *threads = build_self_thread_map();
    if (!threads) { perror("build_self_thread_map"); return -1; }
    perf_data->threads = threads;
    global_threads = threads; // keep your existing global for reuse

    const int nthreads = perf_thread_map__nr(threads);
    perf_data->nthreads = nthreads;

    // open each event for all threads (per-thread mode; cpu map = NULL)
    for (int i = 0; i < (int)num_events; ++i) {
        struct perf_event_attr attr = {
            .size           = sizeof(attr),
            .type           = PERF_TYPE_RAW,
            .config         = events[i],
#if defined(__aarch64__)
            .config1        = 0x2,   // EL0 direct read
#endif
            .exclude_user   = 0,
            .exclude_kernel = 1,     // user-only
            .exclude_hv     = 1,
            .disabled       = 0,
        };

        struct perf_evsel *evsel = perf_evsel__new(&attr);
        if (!evsel) return -1;

        if (perf_evsel__open(evsel, /*cpus=*/NULL, threads)) {
            int e = errno;
            fprintf(stderr, "ev%d OPEN failed (event=0x%x) errno=%d (%s)\n",
                    i, events[i], e, strerror(e));
            perf_evsel__delete(evsel);
            return -1;
        }

        // map control pages (0 == header-only)
        if (perf_evsel__mmap(evsel, 0)) {
            int e = errno;
            fprintf(stderr, "ev%d MMAP failed errno=%d (%s)\n", i, e, strerror(e));
            perf_evsel__close(evsel);
            perf_evsel__delete(evsel);
            return -1;
        }

        perf_data->global_evsel[i] = evsel;
    }

    // stash per-thread mmap_base pointers for each event
    perf_data->pc = calloc((size_t)nthreads * (size_t)num_events,
                           sizeof(struct perf_event_mmap_page*));
    if (!perf_data->pc) return -1;

    for (int t = 0; t < nthreads; ++t) {
        for (int i = 0; i < (int)num_events; ++i) {
            struct perf_event_mmap_page *pc =
                perf_evsel__mmap_base(perf_data->global_evsel[i], /*cpu=*/0, /*thread=*/t);
            PC_AT(i, t) = pc;
            if (!pc) {
                fprintf(stderr, "mmap_base NULL for ev%d thread%d\n", i, t);
                return -1;
            }
            // optional: one-time debug print
            if (i == 0) {
                printf("thr%d: cap_user_rdpmc=%u index=%u pmc_width=%u time_shift=%u\n",
                       t, pc->cap_user_rdpmc, pc->index, pc->pmc_width, pc->time_shift);
            }
        }
    }
    // ---- Auto-arm TLS in the single-thread case (no extra API for users) ----
    if (perf_data->nthreads == 1) {
        g_pmu_tix    = 0;
        g_pmu_pc_row = &perf_data->pc[0];     // row 0
    }
    return 0;
}

// INIT FUNCTION
int init_api(int argc, char **argv, int event_vals[]) {
    __T_START;
    libperf_init(custom_print);
    if (pmu_counter_read(event_vals) != 0) {
        // Handle error
        return -1;
    }
    __T_END;
    return tests_failed == 0 ? 0 : -1;
}

uint64_t process_start_count(struct CountData *cd) {
    if (!perf_data || !g_pmu_pc_row || g_pmu_tix < 0) return (uint64_t)-1;

    struct PMUv3_Bundle_Data *b = &thread_event_counts[slot_for(0)];
    // no context here

    for (uint64_t i = 0; i < num_events; i++) {
        uint64_t v = 0, te = 0, tr = 0;
        struct perf_event_mmap_page *pc = g_pmu_pc_row[i];

        if (pc && pmu_snapshot_fast(pc, &v, &te, &tr) == 0) {
            // fast path: direct EL0 read
            b->start_cnt[i] = v;
        #ifdef PMU_CAPTURE_TE_TR
            b->start_te[i] = te;
            b->start_tr[i] = tr;
        #endif
        } else {
            // fallback: syscall path
            struct perf_counts_values cv = {0};
            if (perf_evsel__read(perf_data->global_evsel[i],
                                 /*cpu_idx=*/0,
                                 /*thread_idx=*/g_pmu_tix,
                                 &cv) == 0) {
                b->start_cnt[i] = cv.val;
            #ifdef PMU_CAPTURE_TE_TR
                b->start_te[i] = cv.ena;
                b->start_tr[i] = cv.run;
            #endif
            } else {
                b->start_cnt[i] = 0; // fallback to zero on error
            }
        }
    }

    return 0;
}
uint64_t process_end_count(struct CountData *cd) {
    if (!perf_data || !g_pmu_pc_row || g_pmu_tix < 0) return (uint64_t)-1;

    struct PMUv3_Bundle_Data *b = &thread_event_counts[slot_for(0)];
    // no context here

    for (uint64_t i = 0; i < num_events; i++) {
        uint64_t v = 0, te = 0, tr = 0;
        struct perf_event_mmap_page *pc = g_pmu_pc_row[i];

        if (pc && pmu_snapshot_fast(pc, &v, &te, &tr) == 0) {
            // fast path: direct EL0 read
            b->end_cnt[i] = v;
        #ifdef PMU_CAPTURE_TE_TR
            b->end_te[i] = te;
            b->end_tr[i] = tr;
        #endif
        } else {
            // fallback: syscall path
            struct perf_counts_values cv = {0};
            if (perf_evsel__read(perf_data->global_evsel[i],
                                 /*cpu_idx=*/0,
                                 /*thread_idx=*/g_pmu_tix,
                                 &cv) == 0) {
                b->end_cnt[i] = cv.val;
            #ifdef PMU_CAPTURE_TE_TR
                b->end_te[i] = cv.ena;
                b->end_tr[i] = cv.run;
            #endif
            } else {
                b->end_cnt[i] = 0; // fallback to zero on error
            }
        }
    }

    return 0;
}

uint64_t get_start_count(struct CountData *cd, const char* context, uint64_t index) {
    if (!perf_data || !g_pmu_pc_row || g_pmu_tix < 0) return (uint64_t)-1;

    struct PMUv3_Bundle_Data *b = &thread_event_counts[slot_for(index)];
    b->context = context;

    for (uint64_t i = 0; i < num_events; i++) {
        uint64_t v = 0, te = 0, tr = 0;
        struct perf_event_mmap_page *pc = g_pmu_pc_row[i];

        if (pc && pmu_snapshot_fast(pc, &v, &te, &tr) == 0) {
            // fast path: direct EL0 read, no syscall
            b->start_cnt[i] = v;
        #ifdef PMU_CAPTURE_TE_TR   // optional: if you extend your struct
            b->start_te[i] = te;
            b->start_tr[i] = tr;
        #endif
        } else {
            // fallback: syscalls via libperf (older kernel or EL0 disabled)
            struct perf_counts_values cv = {0};
            if (perf_evsel__read(perf_data->global_evsel[i], /*cpu_idx=*/0, /*thread_idx=*/g_pmu_tix, &cv) == 0) {
                b->start_cnt[i] = cv.val;
            #ifdef PMU_CAPTURE_TE_TR
                b->start_te[i]  = cv.ena;
                b->start_tr[i]  = cv.run;
            #endif
            } else {
                // keep previous or zero on error
                b->start_cnt[i] = 0;
            }
        }
    }
    return 0;
}

uint64_t get_end_count(struct CountData *cd, const char* context, uint64_t index) {
    if (!perf_data || !g_pmu_pc_row || g_pmu_tix < 0) return (uint64_t)-1;

    struct PMUv3_Bundle_Data *b = &thread_event_counts[slot_for(index)];
    b->context = context;

    for (uint64_t i = 0; i < num_events; i++) {
        uint64_t v = 0, te = 0, tr = 0;
        struct perf_event_mmap_page *pc = g_pmu_pc_row[i];

        if (pc && pmu_snapshot_fast(pc, &v, &te, &tr) == 0) {
            // fast path
            b->end_cnt[i] = v;
        #ifdef PMU_CAPTURE_TE_TR
            b->end_te[i] = te;
            b->end_tr[i] = tr;
        #endif
        } else {
            // fallback
            struct perf_counts_values cv = {0};
            if (perf_evsel__read(perf_data->global_evsel[i], /*cpu_idx=*/0, /*thread_idx=*/g_pmu_tix, &cv) == 0) {
                b->end_cnt[i] = cv.val;
            #ifdef PMU_CAPTURE_TE_TR
                b->end_te[i]  = cv.ena;
                b->end_tr[i]  = cv.run;
            #endif
            } else {
                // keep previous or zero on error
                b->end_cnt[i] = 0; // fallback to zero on error
            }
        }
    }
    return 0;
}

// SHUTDOWN API
int shutdown_resources(void) {
    // Always free bundle allocations, even if init failed.
    free_bundle_memory();

    // If perf_data was never allocated, just reset TLS and return success.
    if (!perf_data) {
        g_pmu_pc_row = NULL;
        g_pmu_tix    = -1;
        global_threads = NULL;
        return 0;
    }

    // Unmap/close/delete each evsel
    for (uint64_t i = 0; i < num_events; i++) {
        if (perf_data->global_evsel[i]) {
            perf_evsel__munmap(perf_data->global_evsel[i]);
            perf_evsel__close(perf_data->global_evsel[i]);
            perf_evsel__delete(perf_data->global_evsel[i]);
            perf_data->global_evsel[i] = NULL;
        }
    }

    // Release thread map (either pointer is fine if they alias)
    if (perf_data->threads) {
        perf_thread_map__put(perf_data->threads);
        perf_data->threads = NULL;
    }
    global_threads = NULL;

    // FREE THE PC MATRIX (the missing piece)
    free(perf_data->pc);
    perf_data->pc = NULL;

    // Reset TLS helpers to avoid dangling pointers
    g_pmu_pc_row = NULL;
    g_pmu_tix    = -1;

    // Finally free the container
    free(perf_data);
    perf_data = NULL;

    return 0;
}

// Function to initialize a bundle
void init_bundle(bundles* bundle) {
    event_values = malloc(num_events * sizeof(int));
    event_names = (char**)malloc(num_events * sizeof(char*));

    for (size_t i = 0; i < num_events; i++) {
        event_values[i] = bundle[i].event_value;
        event_names[i] = (char*)malloc((strlen(bundle[i].name) + 1) * sizeof(char));
        strcpy(event_names[i], bundle[i].name);
    }
}

// Function to free allocated memory
void free_bundle_memory() {
    if (event_names != NULL) {
        for (size_t i = 0; i < num_events; i++) {
            free(event_names[i]);
        }
        free(event_names);
        event_names = NULL;
    }
    if (event_values != NULL) {
        free(event_values);
        event_values = NULL;
    }
}

int pmuv3_bundle_init(int num_bundles) {
    if (num_bundles < 0 || num_bundles >= TOTAL_BUNDLE_NUM) {
        printf("Error: Invalid bundle number %d\n", num_bundles);
        exit(1);
    }

    switch (num_bundles) {
        case 0: num_events = sizeof(bundle0) / sizeof(bundle0[0]); init_bundle(bundle0); break;
        case 1: num_events = sizeof(bundle1) / sizeof(bundle1[0]);init_bundle(bundle1); break;
        case 2: num_events = sizeof(bundle2) / sizeof(bundle2[0]);init_bundle(bundle2); break;
        case 3: num_events = sizeof(bundle3) / sizeof(bundle3[0]);init_bundle(bundle3); break;
        case 4: num_events = sizeof(bundle4) / sizeof(bundle4[0]);init_bundle(bundle4); break;
        case 5: num_events = sizeof(bundle5) / sizeof(bundle5[0]);init_bundle(bundle5); break;
        case 6: num_events = sizeof(bundle6) / sizeof(bundle6[0]);init_bundle(bundle6); break;
        case 7: num_events = sizeof(bundle7) / sizeof(bundle7[0]);init_bundle(bundle7); break;
        case 8: num_events = sizeof(bundle8) / sizeof(bundle8[0]);init_bundle(bundle8); break;
        case 9: num_events = sizeof(bundle9) / sizeof(bundle9[0]);init_bundle(bundle9); break;
        case 10: num_events = sizeof(bundle10) / sizeof(bundle10[0]);init_bundle(bundle10); break;
        case 11: num_events = sizeof(bundle11) / sizeof(bundle11[0]);init_bundle(bundle11); break;
        case 12: num_events = sizeof(bundle12) / sizeof(bundle12[0]);init_bundle(bundle12); break;
        case 13: num_events = sizeof(bundle13) / sizeof(bundle13[0]);init_bundle(bundle13); break;
        case 14: num_events = sizeof(bundle14) / sizeof(bundle14[0]);init_bundle(bundle14); break;
        default:
            printf("Argument should be one of these in the interval [0,14] \n");
            exit(1);
    }

    __T("init api", !init_api(0, NULL, event_values));
}
