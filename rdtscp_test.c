#include <math.h>
#include <stdio.h>
#include <x86intrin.h>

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
  // measurements are pretty small most of the time, since we are literally
  // measuring two successive calls to rdtscp to figure out the overhead of the
  // instrutcion itself.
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

struct rdtscp_stats {
  unsigned long long min;
  unsigned long long max;
  unsigned long long median;
  double mean;
  double stddev;
};

struct rdtscp_stats get_stats(unsigned long long *times, int count) {
  struct rdtscp_stats stats = {
      .min = find_min(times, count),
      .max = find_max(times, count),
      .median = find_median(times, count),
      .mean = find_mean(times, count),
      .stddev = find_stddev(times, count),
  };

  return stats;
}

// Inline the rdtscp function to avoid the function call overhead
// We need to use the ugly unsigned long long return type everywhere because
// thats what the rdtscp instruction returns, although its unlikely that
// times will be that big.
inline unsigned long long rdtscp() {
  // rdtscp returns the amount of CPU cycles since the last rdtscp call
  // It writes
  unsigned int aux;
  return __rdtscp(&aux);
}

struct rdtscp_stats test_rdtscp() {
  for (int i = 0; i < 1000; i++) {
    rdtscp();
  }
  const int count = 10000;
  unsigned long long times[count];

  for (int i = 0; i < count; i++) {
    // We make two calls to rdtscp to measure the clock cycles it takes to
    // execute the instruction itself.
    unsigned long long start = rdtscp();
    unsigned long long end = rdtscp();
    times[i] = end - start;
  }
  struct rdtscp_stats stats = get_stats(times, count);
  return stats;
}

struct rdtscp_stats average_stats(struct rdtscp_stats *stats, int count) {
  struct rdtscp_stats avg_stats = {
      .min = 0,
      .max = 0,
      .mean = 0.0,
      .stddev = 0.0,
  };
  for (int i = 0; i < count; i++) {
    avg_stats.min += stats[i].min;
    avg_stats.max += stats[i].max;
    avg_stats.median += stats[i].median;
    avg_stats.mean += stats[i].mean;
    avg_stats.stddev += stats[i].stddev;
  }
  avg_stats.min /= count;
  avg_stats.max /= count;
  avg_stats.median /= count;
  avg_stats.mean /= count;
  avg_stats.stddev /= count;
  return avg_stats;
}

int main(void) {
  const int count = 1000;
  struct rdtscp_stats stats[count];
  for (int i = 0; i < count; i++) {
    stats[i] = test_rdtscp();
  }

  // Aggregate the stats and report the average values
  struct rdtscp_stats avg_stats = average_stats(stats, count);
  printf("Average min: %llu\n", avg_stats.min);
  printf("Average max: %llu\n", avg_stats.max);
  printf("Average median: %llu\n", avg_stats.median);
  printf("Average mean: %f\n", avg_stats.mean);
  printf("Average stddev: %f\n", avg_stats.stddev);
  return 0;
}