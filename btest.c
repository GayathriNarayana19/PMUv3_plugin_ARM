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

/*
#include <cstdint>
#include <fstream>
#include <vector> 
#include <iostream>
#include "processing.hpp"

#ifdef PMUV3_CPU_BUNDLES
extern "C" {
#ifdef PARENT_DIR
//#include "pmuv3_plugin_bundle.h"
#include "/home/ubuntu/ut_integration/PMUv3_plugin/pmuv3_plugin_bundle.h"
#include "/home/ubuntu/ut_integration/PMUv3_plugin/pmuv3_plugin_helper_bundle.h"
#else
//#include "pmuv3_plugin_bundle.h"
#include "/home/ubuntu/ut_integration/PMUv3_plugin/pmuv3_plugin_bundle.h"
#include "/home/ubuntu/ut_integration/PMUv3_plugin/pmuv3_plugin_helper_bundle.h"
#endif
}
#endif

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

void dunny_test() {
  int k =0;
  uint64_t idx1 = get_next_index();
  //get_start_count(&count_data, "FIRST", idx1);
  process_start_count(&count_data);
    while(k < 500000000) {
             k++;
        }
  //get_end_count(&count_data, "FIRST", idx1);
  process_end_count(&count_data);
  //std::cout<<"Start 1: " << event_counts[idx1].start_cnt[0] << " End 1: " << event_counts[idx1].end_cnt[0] << std::endl;
  uint64_t d0_work = event_counts[0].end_cnt[0] - event_counts[0].start_cnt[0];  
  std::cout<<"Start 1: " << event_counts[0].start_cnt[0] << " End 1: " << event_counts[0].end_cnt[0] << std::endl;
  int j = 0;
  uint64_t idx2 = get_next_index();
  get_start_count(&count_data, "SECOND", idx2);
    while(j < 500000000) {
             j++;
        }
  std::cout<<"Checking values\n";
  get_end_count(&count_data, "SECOND", idx2);
  std::cout<<"Start 2: " << event_counts[idx2].start_cnt[0] << " End 2: " << event_counts[idx2].end_cnt[0] << std::endl;
  uint64_t d0_sec = event_counts[idx2].end_cnt[0] - event_counts[idx2].start_cnt[0];
  std::cout<<"Diff 1: " << d0_work << " Diff 2: " << d0_sec << std::endl;
}
// ---------- main ----------
int main(int argc, char** argv) {
  if (argc != 2) {
    printf("Usage: %s <arg>\n", argv[0]);
    exit(1);
  }
  int cur_bundles_no = atoi(argv[1]);
  pmuv3_bundle_init(cur_bundles_no);
  dunny_test();
  shutdown_resources();
  return EXIT_SUCCESS;
}
*/

#include "/home/ubuntu/ut_integration/PMUv3_plugin/pmuv3_plugin_bundle.h"
#include "/home/ubuntu/ut_integration/PMUv3_plugin/pmuv3_plugin_helper_bundle.h"

int main(int argc, char **argv){
  if (argc != 2) {
        printf("Usage: %s <arg>\n", argv[0]);
	exit(1);
  }
    num_bundles = atoi(argv[1]);
    //int cur_bundle_no = 8;
    pmuv3_bundle_init(num_bundles);
    
        int k = 0;
        process_start_count(&count_data);
        while(k < 500000000) {
             k++;
        }
        process_end_count(&count_data);

        // Shutdown resources
        shutdown_resources();
        // for(int k = 0; k < num_events; ++k) {
        uint64_t diff = event_counts[0].end_cnt[0] - event_counts[0].start_cnt[0];
        //uint64_t diff = event_counts[0].end_cnt[k] - event_counts[0].start_cnt[k];
        //printf("End is %ld, Start is %ld, diff is %ld\n", event_counts[0].end_cnt[k], event_counts[0].start_cnt[k], diff);
        printf("End is %ld, Start is %ld, CPU_CYCLES is %ld\n", event_counts[0].end_cnt[0], event_counts[0].start_cnt[0], diff);
//}
}
