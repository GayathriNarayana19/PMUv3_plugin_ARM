// File: pmuv3_mt_test.cc
// Build:
//   g++ -O2 -pthread -D_GNU_SOURCE -o pmuv3_mt_test pmuv3_mt_test.cc
//
// Run:
//   ./pmuv3_mt_test <bundle_number> <num_threads> [vector_size=100000] [iters=50] [base_cpu=0] [log=/tmp/pmu_rt.log]
//
// Notes:
//   - Follows your instrumentation format: get_next_index(), get_start_count(), get_end_count().
//   - No post-processing: we compute and print deltas directly, and append a simple CSV row.
//   - One thread-local CountData per worker; two instrumented sections per thread: INIT and WORK.
#include <cstdint>
#include <fstream>
#include <vector> 
#include "processing.hpp"
#include <iostream>
extern "C" {
#ifdef PARENT_DIR
#include "pmuv3_plugin_bundle.h"
#else
#include "pmuv3_plugin_bundle.h"
#endif
}

#include <pthread.h>
#include <sched.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <unistd.h>
#include <time.h>

#include <atomic>
#include <cinttypes>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

// Global start barrier: main + all workers
static pthread_barrier_t g_start_barrier;

// Small helper to handle the odd return code
static inline void barrier_wait(pthread_barrier_t* b) {
  int rc = pthread_barrier_wait(b);
  if (rc != 0 && rc != PTHREAD_BARRIER_SERIAL_THREAD) {
    perror("pthread_barrier_wait");
    std::abort();
  }
}

// ---------- small helpers ----------
static inline pid_t gettid_sys() { return (pid_t)syscall(SYS_gettid); }

static void pin_to_cpu(int cpu) {
  cpu_set_t set; CPU_ZERO(&set); CPU_SET(cpu, &set);
  (void)pthread_setaffinity_np(pthread_self(), sizeof(set), &set);
}

static int first_cpu_of_affinity() {
  cpu_set_t set; CPU_ZERO(&set);
  if (pthread_getaffinity_np(pthread_self(), sizeof(set), &set) != 0) return -1;
  for (int c = 0; c < CPU_SETSIZE; ++c) if (CPU_ISSET(c, &set)) return c;
  return -1;
}

static inline uint64_t now_ns() {
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

// ---------- lightweight logging (single file) ----------
static std::mutex g_log_mu;
static const char* g_log_path = "/tmp/pmu_rt.log";

static void log_csv(uint64_t ts, pid_t tid, int cpu, const char* section,
                    uint64_t idx, uint64_t delta_e0) {
  std::lock_guard<std::mutex> lk(g_log_mu);
  FILE* f = fopen(g_log_path, "a");
  if (!f) return;
  // CSV: ts_ns,tid,cpu,section,index,delta_e0
  fprintf(f, "%" PRIu64 ",%d,%d,%s,%" PRIu64 ",%" PRIu64 "\n",
          ts, (int)tid, cpu, section, idx, delta_e0);
  fclose(f);
}

// ---------- toy work ----------
static void init_vectors(std::vector<double>& a, std::vector<double>& b) {
  for (size_t i = 0; i < a.size(); ++i) { a[i] = std::sin((double)i); b[i] = std::cos((double)i); }
}

static void compute_sum(std::vector<double>& out,
                        const std::vector<double>& a,
                        const std::vector<double>& b,
                        int iters) {
  for (int it = 0; it < iters; ++it)
    for (size_t i = 0; i < out.size(); ++i) out[i] = a[i] + b[i];
}

// ---------- worker ----------
struct WorkerArgs {
  int thread_index;
  int base_cpu;
  int vec_size;
  int iters;
};

/*static void worker_main(WorkerArgs wa) {
  // Pin & identify
  int ncpu = sysconf(_SC_NPROCESSORS_ONLN);
  int cpu  = (wa.base_cpu + wa.thread_index) % ncpu;
  pin_to_cpu(cpu);
  // Block here until main calls pmuv3_bundle_init(...) and releases the barrier
  barrier_wait(&g_start_barrier);
  
  pid_t tid = gettid_sys();
  int   t_idx = thread_idx_from_tid(global_threads, tid);
  int   aff = first_cpu_of_affinity();

  // Thread-local data buffers
  std::vector<double> A(wa.vec_size), B(wa.vec_size), R(wa.vec_size);
  CountData count_data; // defined in processing.hpp

  // ---- Section 1: INIT ----
  uint64_t idx1 = get_next_index();               // 3) unique local index
  std::cout<<"Index 1: " << idx1 << std::endl;
  get_start_count(&count_data, "INIT", idx1);     // 4) start
  init_vectors(A, B);
  get_end_count(&count_data, "INIT", idx1);       // 5) end

  // Compute & show delta for event 0 (typically CPU_CYCLES in many bundles)
  uint64_t d0_init = event_counts[t_idx][idx1].end_cnt[0] - event_counts[t_idx][idx1].start_cnt[0];
  uint64_t ts1 = now_ns();
  printf("[PMU] ts=%" PRIu64 "  CPU=%d SEC=INIT start=%ld end=%ld idx=%" PRIu64 " e0=%" PRIu64 "\n",
         ts1, aff, event_counts[t_idx][idx1].start_cnt[0], event_counts[t_idx][idx1].end_cnt[0], idx1, d0_init);
  //log_csv(ts1, event_counts[t_idx][idx % 15].tid, aff, "INIT", idx1, d0_init);

  // ---- Section 2: WORK ----
  uint64_t idx2 = get_next_index();
  get_start_count(&count_data, "WORK", idx2);
  compute_sum(R, A, B, wa.iters);
  get_end_count(&count_data, "WORK", idx2);
  uint64_t d0_work = event_counts[t_idx][idx2].end_cnt[0] - event_counts[t_idx][idx2].start_cnt[0];  
  uint64_t ts2 = now_ns();
  printf("[PMU] ts=%" PRIu64 " CPU=%d SEC=WORK idx=%" PRIu64 " e0=%" PRIu64 "\n",
         ts2, aff, idx2, d0_work);
  //log_csv(ts2, event_counts[t_idx][idx % 15].tid, aff, "WORK", idx2, d0_work);
}*/

void dummy_cycles() {
  int j = 0;
    while(j < 500000000) {
             j++;
        }
}

void dummy_cycles1() {
  int j = 0;
    while(j < 1000000000) {
             j++;
        }
}

static void worker_main_dummy(WorkerArgs wa) {
  // Pin & identify
  int ncpu = sysconf(_SC_NPROCESSORS_ONLN);
  int cpu  = (wa.base_cpu + wa.thread_index) % ncpu;
  pin_to_cpu(cpu);
  // Block here until main calls pmuv3_bundle_init(...) and releases the barrier
  barrier_wait(&g_start_barrier);
  
  pid_t tid = gettid_sys();
  int   t_idx = thread_idx_from_tid(global_threads, tid);
  int   aff = first_cpu_of_affinity();

  // Thread-local data buffers
  std::vector<double> A(wa.vec_size), B(wa.vec_size), R(wa.vec_size);
  CountData count_data; // defined in processing.hpp

  // ---- Section 1: INIT ----
  uint64_t idx1 = get_next_index();               // 3) unique local index
  std::cout<<"Index 1: " << idx1 << std::endl;
  get_start_count(&count_data, "INIT", idx1);     // 4) start
  dummy_cycles();
  get_end_count(&count_data, "INIT", idx1);       // 5) end

  // Compute & show delta for event 0 (typically CPU_CYCLES in many bundles)
  uint64_t d0_init = event_counts[t_idx][idx1].end_cnt[0] - event_counts[t_idx][idx1].start_cnt[0];
  uint64_t ts1 = now_ns();
  printf("[PMU] ts=%" PRIu64 "  CPU=%d SEC=INIT start=%ld end=%ld idx=%" PRIu64 " e0=%" PRIu64 "\n",
         ts1, aff, event_counts[t_idx][idx1].start_cnt[0], event_counts[t_idx][idx1].end_cnt[0], idx1, d0_init);
  //log_csv(ts1, event_counts[t_idx][idx % 15].tid, aff, "INIT", idx1, d0_init);

  // ---- Section 2: WORK ----
  uint64_t idx2 = get_next_index();
  get_start_count(&count_data, "WORK", idx2);
  dummy_cycles1();
  get_end_count(&count_data, "WORK", idx2);
  uint64_t d0_work = event_counts[t_idx][idx2].end_cnt[0] - event_counts[t_idx][idx2].start_cnt[0];  
  uint64_t ts2 = now_ns();
  printf("[PMU] ts=%" PRIu64 " CPU=%d SEC=WORK idx=%" PRIu64 " e0=%" PRIu64 "\n",
         ts2, aff, idx2, d0_work);
  //log_csv(ts2, event_counts[t_idx][idx % 15].tid, aff, "WORK", idx2, d0_work);
}

void dummy() {
  pid_t tid = gettid_sys();
  int   t_idx = thread_idx_from_tid(global_threads, tid);
  int j = 0;
  uint64_t idx3 = get_next_index();
  get_start_count(&count_data, "SECOND", idx3);
    while(j < 500000000) {
             j++;
        }
  std::cout<<"Checking values\n";
  get_end_count(&count_data, "SECOND", idx3);
  std::cout<<"Start 2: " << event_counts[t_idx][idx3].start_cnt[0] << " End 2: " << event_counts[t_idx][idx3].end_cnt[0] << std::endl;
  uint64_t d0_tir = event_counts[t_idx][idx3].end_cnt[0] - event_counts[t_idx][idx3].start_cnt[0];
  std::cout << "Diff: "<< d0_tir;
}

// ---------- usage ----------
static void usage(const char* prog) {
  fprintf(stderr,
    "Usage: %s <bundle_number> <num_threads> [vector_size=100000] [iters=50] [base_cpu=0] [log=/tmp/pmu_rt.log]\n",
    prog);
}

// ---------- main ----------
int main(int argc, char** argv) {
  if (argc < 3) { usage(argv[0]); return EXIT_FAILURE; }

  const int bundle_number = std::atoi(argv[1]);
  const int num_threads   = std::atoi(argv[2]);
  int vector_size         = (argc > 3) ? std::atoi(argv[3]) : 100000;
  int iters               = (argc > 4) ? std::atoi(argv[4]) : 50;
  int base_cpu            = (argc > 5) ? std::atoi(argv[5]) : 0;
  if (argc > 6) g_log_path = argv[6];

  if (bundle_number <= 0 || num_threads <= 0 || vector_size <= 0 || iters <= 0) {
    usage(argv[0]); return EXIT_FAILURE;
  }

  if (pthread_barrier_init(&g_start_barrier, nullptr, num_threads + 1) != 0) {
  perror("pthread_barrier_init");
  return EXIT_FAILURE;
  }

  // launch workers
  std::vector<std::thread> ths;
  ths.reserve((size_t)num_threads);
  for (int i = 0; i < num_threads; ++i) {
    //ths.emplace_back(worker_main, WorkerArgs{i, base_cpu, vector_size, iters});
    ths.emplace_back(worker_main_dummy, WorkerArgs{i, base_cpu, vector_size, iters});
  }
  // 2) initialize bundle once
  if (pmuv3_bundle_init(bundle_number) != 0) {
    fprintf(stderr, "Failed to initialize PMU bundle %d\n", bundle_number);
    return EXIT_FAILURE;
  }

  // release everyone at once
  barrier_wait(&g_start_barrier);
/*
  // launch workers
  std::vector<std::thread> ths;
  ths.reserve((size_t)num_threads);
  for (int i = 0; i < num_threads; ++i) {
    ths.emplace_back(worker_main, WorkerArgs{i, base_cpu, vector_size, iters});
  }
*/
  for (auto& t : ths) t.join();
  dummy();
  // 7) shutdown resources (no process_data; we already printed/logged)
  shutdown_resources();
  // clean up
  pthread_barrier_destroy(&g_start_barrier);
  return EXIT_SUCCESS;
}

