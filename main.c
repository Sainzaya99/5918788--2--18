#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
double get_time_sec(void) {
    LARGE_INTEGER freq, counter;
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);
    return (double)counter.QuadPart / (double)freq.QuadPart;
}
#else
#include <time.h>
double get_time_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}
#endif

#define MAX_STUDENTS 100
#define MAX_CAPACITY 300
#define MAX_BUCKETS  150

typedef struct {
    int id;
    char name[64];
    char gender[8];
    int korean;
    int english;
    int math;
    int total;
} Student;

typedef struct {
    int m;                         
    int s;                          
    int capacity;                  
    int occupied[MAX_CAPACITY];     
    Student table[MAX_CAPACITY];    
    int bucket_counts[MAX_BUCKETS]; 
    int collisions;                 
    int max_probe;               
    int (*hash_func)(int, int);    
} HashTable;

int hash_division(int key, int m) {
    return key % m;
}

int hash_mid_square(int key, int m) {
    long long sq = (long long)key * (long long)key;
    int mid_digits = (int)((sq / 10000) % 1000);
    return mid_digits % m;
}

int hash_folding(int key, int m) {
    int part1 = key / 10000;
    int part2 = (key / 100) % 100;
    int part3 = key % 100;
    return (part1 + part2 + part3) % m;
}

void init_hash_table(HashTable* ht, int m, int s, int (*hash_func)(int, int)) {
    ht->m = m;
    ht->s = s;
    ht->capacity = m * s;
    ht->collisions = 0;
    ht->max_probe = 0;
    ht->hash_func = hash_func;

    for (int i = 0; i < ht->capacity; i++) {
        ht->occupied[i] = 0;
    }
    for (int i = 0; i < m; i++) {
        ht->bucket_counts[i] = 0;
    }
}

void insert_hash_table(HashTable* ht, Student st) {
    int bucket = ht->hash_func(st.id, ht->m);
    ht->bucket_counts[bucket]++;

    int start_slot = bucket * ht->s;
    int probe_len = 0;

    for (int step = 0; step < ht->capacity; step++) {
        int idx = (start_slot + step) % ht->capacity;
        probe_len++;

        if (!ht->occupied[idx]) {
            ht->occupied[idx] = 1;
            ht->table[idx] = st;
            if (probe_len > ht->max_probe) {
                ht->max_probe = probe_len;
            }
            return;
        }
        else {
            ht->collisions++;
        }
    }
}

Student* search_hash_table(HashTable* ht, int key) {
    int bucket = ht->hash_func(key, ht->m);
    int start_slot = bucket * ht->s;

    for (int step = 0; step < ht->capacity; step++) {
        int idx = (start_slot + step) % ht->capacity;
        if (!ht->occupied[idx]) {
            return NULL;
        }
        if (ht->table[idx].id == key) {
            return &ht->table[idx];
        }
    }
    return NULL;
}

int compare_by_id(const void* a, const void* b) {
    const Student* s1 = (const Student*)a;
    const Student* s2 = (const Student*)b;
    if (s1->id < s2->id) return -1;
    if (s1->id > s2->id) return 1;
    return 0;
}

Student* binary_search_students(Student arr[], int n, int target_id) {
    int left = 0, right = n - 1;
    while (left <= right) {
        int mid = left + (right - left) / 2;
        if (arr[mid].id == target_id) {
            return &arr[mid];
        }
        else if (arr[mid].id < target_id) {
            left = mid + 1;
        }
        else {
            right = mid - 1;
        }
    }
    return NULL;
}

int load_students(Student students[], int max_count) {
    const char* paths[] = {
        "dataset_id_ascending(100 sampled).csv",
        "../dataset_id_ascending(100 sampled).csv",
        "../../dataset_id_ascending(100 sampled).csv"
    };
    FILE* fp = NULL;
    for (int i = 0; i < 3; i++) {
        fp = fopen(paths[i], "r");
        if (fp != NULL) break;
    }
    if (fp == NULL) {
        printf("Error: Cannot open dataset_id_ascending(100 sampled).csv\n");
        return -1;
    }

    char line[256];
    int count = 0;
    int is_first_line = 1;

    while (fgets(line, sizeof(line), fp) && count < max_count) {
        char* p = line;
        if ((unsigned char)p[0] == 0xEF &&
            (unsigned char)p[1] == 0xBB &&
            (unsigned char)p[2] == 0xBF) {
            p += 3;
        }
        if (is_first_line) {
            is_first_line = 0;
            if (strncmp(p, "ID", 2) == 0) continue;
        }

        Student st;
        if (sscanf(p, "%d,%63[^,],%7[^,],%d,%d,%d",
            &st.id, st.name, st.gender,
            &st.korean, &st.english, &st.math) == 6) {
            st.total = st.korean + st.english + st.math;
            students[count++] = st;
        }
    }

    fclose(fp);
    return count;
}

void print_bucket_distribution(const char* name, HashTable* ht) {
    int freq[20] = { 0 };
    int max_k = 0;

    for (int i = 0; i < ht->m; i++) {
        int c = ht->bucket_counts[i];
        if (c < 20) freq[c]++;
        if (c > max_k) max_k = c;
    }

    printf("- %-10s: ", name);
    for (int k = 0; k <= max_k; k++) {
        printf("%d keys: %d buckets%s", k, freq[k], (k < max_k ? ", " : "\n"));
    }

    printf("  Bucket counts (0~%d): [", ht->m - 1);
    for (int i = 0; i < ht->m; i++) {
        printf("%d%s", ht->bucket_counts[i], (i < ht->m - 1 ? ", " : "]\n"));
    }
}

int main(void) {
    Student students[MAX_STUDENTS];
    int n = load_students(students, MAX_STUDENTS);
    if (n <= 0) return 1;

    HashTable ht_prime, ht_nonprime;
    init_hash_table(&ht_prime, 101, 2, hash_division);
    init_hash_table(&ht_nonprime, 100, 2, hash_division);

    for (int i = 0; i < n; i++) {
        insert_hash_table(&ht_prime, students[i]);
        insert_hash_table(&ht_nonprime, students[i]);
    }

    printf("[Experiment 1] Prime vs Non-Prime\n\n");
    printf("m     s     Capacity     Collisions\n");
    printf("-----------------------------------\n");
    printf("%-5d %-5d %-12d %d\n", ht_prime.m, ht_prime.s, ht_prime.capacity, ht_prime.collisions);
    printf("%-5d %-5d %-12d %d\n\n", ht_nonprime.m, ht_nonprime.s, ht_nonprime.capacity, ht_nonprime.collisions);

    HashTable ht_div, ht_mid, ht_fold;
    init_hash_table(&ht_div, 101, 2, hash_division);
    init_hash_table(&ht_mid, 101, 2, hash_mid_square);
    init_hash_table(&ht_fold, 101, 2, hash_folding);

    for (int i = 0; i < n; i++) {
        insert_hash_table(&ht_div, students[i]);
        insert_hash_table(&ht_mid, students[i]);
        insert_hash_table(&ht_fold, students[i]);
    }

    printf("[Experiment 2] Hash Functions\n\n");
    printf("Method       Collisions    Max Probe Length\n");
    printf("--------------------------------------------\n");
    printf("%-12s %-13d %d\n", "Division", ht_div.collisions, ht_div.max_probe);
    printf("%-12s %-13d %d\n", "Mid-Square", ht_mid.collisions, ht_mid.max_probe);
    printf("%-12s %-13d %d\n\n", "Folding", ht_fold.collisions, ht_fold.max_probe);

    printf("[Bucket Key Distribution (m = 101)]\n");
    print_bucket_distribution("Division", &ht_div);
    print_bucket_distribution("Mid-Square", &ht_mid);
    print_bucket_distribution("Folding", &ht_fold);

    int target_id = students[81].id; 
    int K = 1000000;

    Student* found = search_hash_table(&ht_div, target_id);
    printf("\n[Search Result Check] Target ID: %d\n", target_id);
    if (found != NULL) {
        printf("Name: %s, Korean: %d, English: %d, Math: %d, Total: %d\n",
            found->name, found->korean, found->english, found->math, found->total);
    }

    Student sorted_students[MAX_STUDENTS];
    memcpy(sorted_students, students, sizeof(Student) * n);
    qsort(sorted_students, n, sizeof(Student), compare_by_id);

    volatile int sink = 0; 

    double t0 = get_time_sec();
    for (int i = 0; i < K; i++) {
        Student* res = search_hash_table(&ht_div, target_id);
        if (res) sink += res->total;
    }
    double t1 = get_time_sec();
    double hash_total = t1 - t0;
    double hash_avg = hash_total / K;

    t0 = get_time_sec();
    for (int i = 0; i < K; i++) {
        Student* res = binary_search_students(sorted_students, n, target_id);
        if (res) sink += res->total;
    }
    t1 = get_time_sec();
    double bin_total = t1 - t0;
    double bin_avg = bin_total / K;

    printf("\n[Experiment 3] Search Performance\n\n");
    printf("Searches : %d\n\n", K);
    printf("Method           Total Time     Average Time\n");
    printf("------------------------------------------------\n");
    printf("Hash Search      %.6f s     %.9f s\n", hash_total, hash_avg);
    printf("Binary Search    %.6f s     %.9f s\n", bin_total, bin_avg);

    return 0;
}