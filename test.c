/*
 * MIT License
 * Copyright (c) [Year] ARM-software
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

#include "/home/ubuntu/ut_integration/PMUv3_plugin/pmuv3_plugin_bundle.h"
#include "/home/ubuntu/ut_integration/PMUv3_plugin/pmuv3_plugin_helper_bundle.h"
#include "/home/ubuntu/ut_integration/PMUv3_plugin/processing.h"
int main(int argc, char **argv){
  if (argc != 2) {
        printf("Usage: %s <arg>\n", argv[0]);
	exit(1);
  }
    num_bundles = atoi(argv[1]);
    //int cur_bundle_no = 8;
    pmuv3_bundle_init(num_bundles);
    
        int k = 0;
        int j = 0;
        uint64_t idx1 = get_next_index();               // 3) unique local index
        //std::cout<<"Index 1: " << idx1 << std::endl;
        get_start_count(&count_data, "INIT", idx1);     // 4) start
        //process_start_count(&count_data);
        while(k < 500000000) {
             k++;
        }
        //process_end_count(&count_data);
        get_end_count(&count_data, "INIT", idx1);     // 4) start
        
        uint64_t idx2 = get_next_index();
        get_start_count(&count_data, "WORK", idx2);
        while(j < 1000000000) {
             j++;
        }
        get_end_count(&count_data, "WORK", idx2);
        //post_process(num_bundles);
        process_data(num_bundles);
        // Shutdown resources
        shutdown_resources();
        // for(int k = 0; k < num_events; ++k) {
        //uint64_t diff = event_counts[0].end_cnt[0] - event_counts[0].start_cnt[0];
        //uint64_t diff = event_counts[0].end_cnt[k] - event_counts[0].start_cnt[k];
        //printf("End is %ld, Start is %ld, diff is %ld\n", event_counts[0].end_cnt[k], event_counts[0].start_cnt[k], diff);
        //printf("End is %ld, Start is %ld, CPU_CYCLES is %ld\n", event_counts[0].end_cnt[0], event_counts[0].start_cnt[0], diff);
//}
}

