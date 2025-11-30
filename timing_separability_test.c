#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <x86intrin.h>

// Inline the rdtscp function to avoid the function call overhead
// We need to use the ugly unsigned long long return type everywhere because
// thats what the rdtscp instruction returns, although its unlikely that
// times will be so large that it would need this much precision.
inline unsigned long long rdtscp() {
  // rdtscp returns the amount of CPU cycles since the last rdtscp call
  unsigned int aux;
  return __rdtscp(&aux);
}

unsigned long long find_min(unsigned long long *times, int count) {
  unsigned long long min = times[0];
  for (int i = 1; i < count; i++) {
    if (times[i] < min) {
      min = times[i];
    }
  }
  return min;
}

unsigned long long find_max(unsigned long long *times, int count) {
  unsigned long long max = times[0];
  for (int i = 1; i < count; i++) {
    if (times[i] > max) {
      max = times[i];
    }
  }
  return max;
}

int compare(const void *a, const void *b) {
  // qsort needs a compare function that takes void pointers, so we need to cast
  // the pointers to unsigned long long pointers before the dereference and then
  // compare the values
  unsigned long long va = *(unsigned long long *)a;
  unsigned long long vb = *(unsigned long long *)b;
  if (va < vb)
    return -1;
  if (va > vb)
    return 1;
  return 0;
}

unsigned long long find_median(unsigned long long *times, int count) {
  qsort(times, count, sizeof(unsigned long long), compare);
  return times[count / 2];
}

unsigned long long find_mean(unsigned long long *times, int count) {
  // This might overflow, but we dont expect it to because the times are time
  // measurements are pretty small most of the time
  double sum = 0.0;
  for (int i = 0; i < count; i++) {
    sum += times[i];
  }
  return sum / (double)count;
}

unsigned long long find_stddev(unsigned long long *times, int count) {
  unsigned long long mean = find_mean(times, count);
  double sum = 0.0;
  for (int i = 0; i < count; i++) {
    sum += (times[i] - mean) * (times[i] - mean);
  }
  return sqrt(sum / (double)count);
}

// Really annoying to have to duplicate the functions for double precision
// but thats what we gotta do in C I guess.
double find_min_double(double *vals, int count) {
  double min = vals[0];
  for (int i = 1; i < count; i++) {
    if (vals[i] < min)
      min = vals[i];
  }
  return min;
}

double find_max_double(double *vals, int count) {
  double max = vals[0];
  for (int i = 1; i < count; i++) {
    if (vals[i] > max)
      max = vals[i];
  }
  return max;
}

double find_mean_double(double *vals, int count) {
  double sum = 0.0;
  for (int i = 0; i < count; i++) {
    sum += vals[i];
  }
  return sum / count;
}

double find_stddev_double(double *vals, int count) {
  double mean = find_mean_double(vals, count);
  double sum = 0.0;
  for (int i = 0; i < count; i++) {
    sum += (vals[i] - mean) * (vals[i] - mean);
  }
  return sqrt(sum / count);
}

double find_median_double(double *vals, int count) {
  qsort(vals, count, sizeof(double), compare);
  return vals[count / 2];
}

void test_timing_separability(unsigned long long *hit_times,
                              unsigned long long *miss_times, int count) {
  const int array_size = 1024 * 1024;
  char *array = mmap(NULL, array_size, PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  memset(array, 1, array_size);

  // Now target points to the middle of the array
  char *target = array + 4096;
  // Volatile makes sure that its not optimized away by the compiler
  volatile char temp = *target;

  for (int i = 0; i < 10000; i++) {
    _mm_mfence(); // Memory barrier prevents reordering or any speculative
                  // fetching between subsequent mfence calls in the loop
    unsigned long long start = rdtscp();
    // Access the target location, it should be in the cache already
    temp = *target;
    unsigned long long end = rdtscp();
    hit_times[i] = end - start;
  }

  for (int i = 0; i < 10000; i++) {
    _mm_clflush(target); // Flush the cache line containing the target location
    _mm_mfence(); // Memory barrier prevents reordering or any speculative
                  // fetching between subsequent mfence calls in the loop
    unsigned long long start = rdtscp();
    // Access the target location, it should not be in the cache because we
    // flushed it
    temp = *target;
    unsigned long long end = rdtscp();
    miss_times[i] = end - start;
  }
}

int main(void) {
  const int count = 10000;   // Number of times to run the test to measure cache
                             // hit and miss times
  const int num_runs = 1000; // Number of runs to average the statistics over

  // Arrays to store statistics from each run
  double hit_mins[num_runs], hit_maxs[num_runs], hit_means[num_runs],
      hit_medians[num_runs], hit_stddevs[num_runs];
  double miss_mins[num_runs], miss_maxs[num_runs], miss_means[num_runs],
      miss_medians[num_runs], miss_stddevs[num_runs];

  unsigned long long hit_times[count];
  unsigned long long miss_times[count];

  for (int run = 0; run < num_runs; run++) {
    test_timing_separability(hit_times, miss_times, count);

    // Store statistics for this run
    hit_mins[run] = find_min(hit_times, count);
    hit_maxs[run] = find_max(hit_times, count);
    hit_means[run] = find_mean(hit_times, count);
    hit_medians[run] = find_median(hit_times, count);
    hit_stddevs[run] = find_stddev(hit_times, count);

    miss_mins[run] = find_min(miss_times, count);
    miss_maxs[run] = find_max(miss_times, count);
    miss_means[run] = find_mean(miss_times, count);
    miss_medians[run] = find_median(miss_times, count);
    miss_stddevs[run] = find_stddev(miss_times, count);

    if ((run + 1) % 100 == 0) {
      printf("Completed %d/%d runs\n", run + 1, num_runs);
    }
  }

  // Print results
  printf("Cache hit cycles across runs:\n");
  printf("Min times: ");
  printf("Min: %.2f, Max: %.2f, Mean: %.2f, Median: %.2f, StdDev: "
         "%.2f\n",
         find_min_double(hit_mins, num_runs),
         find_max_double(hit_mins, num_runs),
         find_mean_double(hit_mins, num_runs),
         find_median_double(hit_mins, num_runs),
         find_stddev_double(hit_mins, num_runs));
  printf("Max times: ");
  printf("Min: %.2f, Max: %.2f, Mean: %.2f, Median: %.2f, StdDev: "
         "%.2f\n",
         find_min_double(hit_maxs, num_runs),
         find_max_double(hit_maxs, num_runs),
         find_mean_double(hit_maxs, num_runs),
         find_median_double(hit_maxs, num_runs),
         find_stddev_double(hit_maxs, num_runs));
  printf("Mean times: ");
  printf("Min: %.2f, Max: %.2f, Mean: %.2f, Median: %.2f, StdDev: "
         "%.2f\n",
         find_min_double(hit_means, num_runs),
         find_max_double(hit_means, num_runs),
         find_mean_double(hit_means, num_runs),
         find_median_double(hit_means, num_runs),
         find_stddev_double(hit_means, num_runs));
  printf("Median times: ");
  printf("Min: %.2f, Max: %.2f, Mean: %.2f, Median: %.2f, StdDev: "
         "%.2f\n",
         find_min_double(hit_medians, num_runs),
         find_max_double(hit_medians, num_runs),
         find_mean_double(hit_medians, num_runs),
         find_median_double(hit_medians, num_runs),
         find_stddev_double(hit_medians, num_runs));
  printf("StdDev times: ");
  printf("Min: %.2f, Max: %.2f, Mean: %.2f, Median: %.2f, StdDev: "
         "%.2f\n",
         find_min_double(hit_stddevs, num_runs),
         find_max_double(hit_stddevs, num_runs),
         find_mean_double(hit_stddevs, num_runs),
         find_median_double(hit_stddevs, num_runs),
         find_stddev_double(hit_stddevs, num_runs));

  printf("Cache miss cycles across runs:\n");
  printf("Min times: ");
  printf("Min: %.2f, Max: %.2f, Mean: %.2f, Median: %.2f, StdDev: "
         "%.2f\n",
         find_min_double(miss_mins, num_runs),
         find_max_double(miss_mins, num_runs),
         find_mean_double(miss_mins, num_runs),
         find_median_double(miss_mins, num_runs),
         find_stddev_double(miss_mins, num_runs));
  printf("Max times: ");
  printf("Min: %.2f, Max: %.2f, Mean: %.2f, Median: %.2f, StdDev: "
         "%.2f\n",
         find_min_double(miss_maxs, num_runs),
         find_max_double(miss_maxs, num_runs),
         find_mean_double(miss_maxs, num_runs),
         find_median_double(miss_maxs, num_runs),
         find_stddev_double(miss_maxs, num_runs));
  printf("Mean times: ");
  printf("Min: %.2f, Max: %.2f, Mean: %.2f, Median: %.2f, StdDev: "
         "%.2f\n",
         find_min_double(miss_means, num_runs),
         find_max_double(miss_means, num_runs),
         find_mean_double(miss_means, num_runs),
         find_median_double(miss_means, num_runs),
         find_stddev_double(miss_means, num_runs));
  printf("Median times: ");
  printf("Min: %.2f, Max: %.2f, Mean: %.2f, Median: %.2f, StdDev: "
         "%.2f\n",
         find_min_double(miss_medians, num_runs),
         find_max_double(miss_medians, num_runs),
         find_mean_double(miss_medians, num_runs),
         find_median_double(miss_medians, num_runs),
         find_stddev_double(miss_medians, num_runs));
  printf("StdDev times: ");
  printf("Min: %.2f, Max: %.2f, Mean: %.2f, Median: %.2f, StdDev: "
         "%.2f\n",
         find_min_double(miss_stddevs, num_runs),
         find_max_double(miss_stddevs, num_runs),
         find_mean_double(miss_stddevs, num_runs),
         find_median_double(miss_stddevs, num_runs),
         find_stddev_double(miss_stddevs, num_runs));
  return 0;
}