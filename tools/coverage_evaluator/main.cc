// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <unistd.h>

#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <vector>

#include "libcoverage.h"
#include "libreprl.h"

using namespace std;
using namespace std::filesystem;

struct shmem_data* local_edge_set;

string read_file_into_string(string filename) {
  ifstream f(filename, ifstream::in);
  stringstream ss;
  ss << f.rdbuf();
  return ss.str();
}

void copy_covmap_to_local(cov_context* s) {
  uint64_t* current = (uint64_t*)s->shmem->edges;
  uint64_t* end = (uint64_t*)(s->shmem->edges + s->bitmap_size);
  uint64_t* local = (uint64_t*)(local_edge_set->edges);
  while (current <= end) {
    *local |= *current;
    local++;
    current++;
  }
}

uint32_t count_on_edges(uint32_t start, uint32_t end) {
  uint32_t count = 0;
  if (end == -1) end = __UINT32_MAX__;
  for (uint32_t i = start + 1; i <= local_edge_set->num_edges && i <= end;
       ++i) {
    count += !!(local_edge_set->edges[i / 8] & (1 << (i % 8)));
  }
  return count;
}

char** convert_to_c_array(const vector<string>& A) {
  size_t length = A.size();
  char** ret = new char*[length + 1];
  for (size_t i = 0; i < length; i++) {
    ret[i] = strdup(A[i].c_str());
  }
  ret[length] = nullptr;
  return ret;
}

void free_c_array_of_strings(char** to_destroy) {
  for (char** it = to_destroy; *it != nullptr; it++) {
    free(*it);
  }
  delete to_destroy;
}

void run_and_add_to_coverage(const string& path, char** argv, bool verbose) {
  struct reprl_context* ctx = reprl_create_context();
  if (ctx == nullptr) {
    printf("Context creation failed for %s\n", path.c_str());
    exit(1);
  }

  struct cov_context cov_ctx;
  cov_ctx.id = 0;
  char shm_key[1024];
  snprintf(shm_key, 1024, "shm_id_%d_%d", getpid(), cov_ctx.id);
  cov_initialize(&cov_ctx);

  char** envp = convert_to_c_array({string("SHM_ID=") + shm_key});
  if (reprl_initialize_context(ctx, argv, envp, 1, 1)) {
    printf("Failed to initialize REPRL context: %s\n",
           reprl_get_last_error(ctx));
  }
  free_c_array_of_strings(envp);

  string script = read_file_into_string(path);
  int64_t exec_time;
  int status;
  status = reprl_execute(ctx, "", 0, 1000, &exec_time, false);
  if (status < 0) {
    printf("Error during execution of %s:\n%s\n", path.c_str(),
           reprl_get_last_error(ctx));
    printf("stdout:\n%s\n", reprl_fetch_stdout(ctx));
    printf("stderr:\n%s\n", reprl_fetch_stderr(ctx));
    exit(1);
  }
  cov_finish_initialization(&cov_ctx);
  if (local_edge_set == nullptr) {
    local_edge_set = (shmem_data*)calloc(SHM_SIZE, 1);
    local_edge_set->num_edges = cov_ctx.shmem->num_edges;
  } else {
    if (local_edge_set->num_edges != cov_ctx.shmem->num_edges) {
      printf("ERROR: Coverage set changed its size.\n");
    }
  }

  status = reprl_execute(ctx, script.c_str(), script.length(), 1000, &exec_time,
                         true);
  if (verbose || status < 0) {
    printf("stdout:\n%s\n", reprl_fetch_stdout(ctx));
    printf("stderr:\n%s\n", reprl_fetch_stderr(ctx));
  }

  if (status < 0) {
    printf("Error during execution of %s:\n%s", path.c_str(),
           reprl_get_last_error(ctx));
    exit(1);
  }

  if (local_edge_set->num_edges != cov_ctx.shmem->num_edges) {
    printf("ERROR: Coverage set changed its size.\n");
  }
  copy_covmap_to_local(&cov_ctx);

  cov_shutdown(&cov_ctx);
  reprl_destroy_context(ctx);
}

// returns files sorted by timestamp
vector<std::filesystem::directory_entry> get_sorted_files(const string& path) {
  map<pair<std::filesystem::file_time_type, int>,
      std::filesystem::directory_entry>
      M;
  int it = 0;
  for (const auto& entry : std::filesystem::directory_iterator(path)) {
    M[{entry.last_write_time(), it++}] = entry;
  }
  vector<std::filesystem::directory_entry> ret;
  for (auto x : M) {
    ret.push_back(x.second);
  }
  return ret;
}

int main(int argc, char* argv[]) {
  std::string path_to_dir = argv[1];
  int border = atoi(argv[2]);
  std::string path_to_d8 = argv[3];

  int it = 0;
  run_and_add_to_coverage("/dev/null", argv + 3, true);
  for (const auto& entry : get_sorted_files(path_to_dir)) {
    std::cout << entry.path() << " " << it++ << std::endl;
    run_and_add_to_coverage(entry.path(), argv + 3, true);
    std::cout << count_on_edges(0, border) << " " << count_on_edges(border, -1)
              << std::endl;
  }
}
