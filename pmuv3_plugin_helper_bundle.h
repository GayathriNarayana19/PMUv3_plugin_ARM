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
 * Description: This plugin supports the initialization of performance monitoring for specific hardware events, reads cycle counts and cleans up the resources after that)
 */

#ifndef PMUV3_INCLUDES_H_BUNDLE

#define PMUV3_INCLUDES_H_BUNDLE
#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <linux/perf_event.h>
#include <perf/cpumap.h>
#include <perf/threadmap.h>
#include <perf/evsel.h>
#include <internal/tests.h>
#include <sys/mman.h>
#include <time.h>
#include <inttypes.h>
#include <asm/unistd.h>
#include <stdint.h>
#include <linux/kernel.h>
#include <unistd.h>
#include <sys/syscall.h>
#include <dirent.h>
#include <ctype.h>
#include <perf/evlist.h>
#include <errno.h>

#define MAX_EVENTS 7
// Defines the number of distinct per-thread instrumentation data it can store before over-writing the array again.
#define PMU_RING_SLOTS 8192    // Increase this value if there are more ROIs to be instrumented
#define TOTAL_BUNDLE_NUM 15
// Access the mmap control page for (event i, thread t)
#define PC_AT(ev_idx, thr_idx) (perf_data->pc[(thr_idx) * num_events + (ev_idx)])

// ---------- public globals ----------
struct PerfData {
    struct perf_evsel *global_evsel[MAX_EVENTS];      // one evsel per event
    struct perf_event_mmap_page **pc;                 // flattened [nthreads * num_events]
    int nthreads;                                     // number of threads opened
    struct perf_thread_map *threads;                  // TID map opened at init
};

// ---------- per-thread bundle ring ----------
struct PMUv3_Bundle_Data {
    uint64_t start_cnt[MAX_EVENTS];
    uint64_t end_cnt[MAX_EVENTS];
    const char *context;
};

struct CountData {
    struct perf_counts_values global_count[MAX_EVENTS];
};

extern struct PerfData *perf_data;
extern struct CountData count_data;
// keep only one extern for this
extern struct perf_thread_map *global_threads;

extern uint64_t num_events;
extern int num_bundles;
extern int *event_values;
extern char **event_names;

extern __thread struct PMUv3_Bundle_Data thread_event_counts[PMU_RING_SLOTS];
extern __thread int g_pmu_tix;
extern __thread struct perf_event_mmap_page **g_pmu_pc_row;

int pmu_counter_read(int events[]);
int pmuv3_register_current_thread(void);

// Use this function for post_processing if index exceeds the value of PMU_RING_SLOTS
static inline unsigned pmu_slot(uint64_t idx) {
#if (PMU_RING_SLOTS & (PMU_RING_SLOTS - 1)) == 0
    return (unsigned)(idx & (PMU_RING_SLOTS - 1));  
#else
    return (unsigned)(idx % PMU_RING_SLOTS);
#endif
}

static inline uint64_t slot_for(uint64_t index) {
    return pmu_slot(index);
}

// ---------- bundles ----------
typedef const struct {
    const char *name;
    uint8_t     event_value;
} bundles;

extern bundles bundle0[];
extern bundles bundle1[];
extern bundles bundle2[];
extern bundles bundle3[];
extern bundles bundle4[];
extern bundles bundle5[];
extern bundles bundle6[];
extern bundles bundle7[];
extern bundles bundle8[];
extern bundles bundle9[];
extern bundles bundle10[];
extern bundles bundle11[];
extern bundles bundle12[];
extern bundles bundle13[];
extern bundles bundle14[];

// ---------- plugin API ----------
int custom_print(enum libperf_print_level level, const char *fmt, va_list ap);
#endif // PMUV3_INCLUDES_H_BUNDLE

