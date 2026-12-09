#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MAX_STUDENTS 100
#define MAX_CAP 1000
#define REPEAT 1000000

typedef struct {
    long long id;
    char name[16];
    char gender;
    int korean, english, math;
} Student;

Student students[MAX_STUDENTS];
int n_students = 0;

typedef struct {
    int used;
    int idx;
} Slot;

Slot table[MAX_CAP];
long long collisions = 0;
int max_probe = 0;

typedef int (*HashFn)(long long, int);

int load_csv(FILE *fp) {
    char line[256];
    int n = 0;
    fgets(line, sizeof(line), fp);
    while (n < MAX_STUDENTS && fgets(line, sizeof(line), fp)) {
        Student *s = &students[n];
        int r = sscanf(line, "%lld,%15[^,],%c,%d,%d,%d",
                       &s->id, s->name, &s->gender,
                       &s->korean, &s->english, &s->math);
        if (r == 6) n++;
    }
    return n;
}

int hash_division(long long id, int m) {
    return (int)(id % m);
}

int hash_midsquare(long long id, int m) {
    long long sq = id * id;
    long long mid = (sq / 1000) % 10000;
    return (int)(mid % m);
}

int hash_folding(long long id, int m) {
    long long sum = (id / 1000) + (id % 1000);
    return (int)(sum % m);
}

void insert(int m, int s, int h, int idx) {
    int total = m * s;
    int start = h * s;
    int probes = 0;
    for (int k = 0; k < total; k++) {
        int pos = (start + k) % total;
        probes++;
        if (!table[pos].used) {
            table[pos].used = 1;
            table[pos].idx = idx;
            break;
        } else {
            collisions++;
        }
    }
    if (probes > max_probe) max_probe = probes;
}

void build_table(int m, int s, HashFn fn, int dist[]) {
    memset(table, 0, sizeof(table));
    memset(dist, 0, m * sizeof(int));
    collisions = 0;
    max_probe = 0;
    for (int i = 0; i < n_students; i++) {
        int h = fn(students[i].id, m);
        dist[h]++;
        insert(m, s, h, i);
    }
}

void print_distribution(const char *name, int dist[], int m) {
    int maxper = 0;
    for (int b = 0; b < m; b++)
        if (dist[b] > maxper) maxper = dist[b];

    printf("\n[%s] Bucket distribution\n", name);
    for (int c = 0; c <= maxper; c++) {
        int cnt = 0;
        for (int b = 0; b < m; b++)
            if (dist[b] == c) cnt++;
        printf("  %d ta kalit tushgan bucketlar soni: %d\n", c, cnt);
    }
    printf("  Bucket:kalit_soni\n");
    for (int b = 0; b < m; b++) {
        printf("%3d:%d ", b, dist[b]);
        if ((b + 1) % 10 == 0) printf("\n");
    }
    printf("\n");
}

// Xesh qidirish: boshlang'ich bucketdan slotlarni birin-ketin tekshiradi
int hash_search(int m, int s, HashFn fn, long long key) {
    int total = m * s;
    int start = fn(key, m) * s;
    for (int k = 0; k < total; k++) {
        int pos = (start + k) % total;
        if (!table[pos].used) return -1;                       // bo'sh slot: yo'q
        if (students[table[pos].idx].id == key) return table[pos].idx;
    }
    return -1;
}

int cmp_ll(const void *a, const void *b) {
    long long x = *(const long long *)a;
    long long y = *(const long long *)b;
    return (x > y) - (x < y);
}

// Ikkilik qidirish (saralangan massivda)
int binary_search_id(long long arr[], int n, long long key) {
    int low = 0, high = n - 1;
    while (low <= high) {
        int mid = (low + high) / 2;
        if (arr[mid] == key) return mid;
        else if (arr[mid] < key) low = mid + 1;
        else high = mid - 1;
    }
    return -1;
}

int main(void) {
    FILE *fp = fopen("dataset.csv", "r");
    int from_file = 1;
    if (!fp) {
        fp = stdin;
        from_file = 0;
    }
    n_students = load_csv(fp);
    if (from_file) fclose(fp);
    printf("Yuklandi: %d ta talaba\n\n", n_students);

    int dist[MAX_CAP];

    // ---- Tajriba 1 ----
    printf("[Experiment 1] Prime vs Non-Prime\n\n");
    printf("m     s     Capacity     Collisions\n");
    printf("-----------------------------------\n");
    build_table(101, 2, hash_division, dist);
    printf("%-5d %-5d %-12d %lld\n", 101, 2, 202, collisions);
    build_table(100, 2, hash_division, dist);
    printf("%-5d %-5d %-12d %lld\n", 100, 2, 200, collisions);

    // ---- Tajriba 2 ----
    printf("\n[Experiment 2] Hash Functions (m=101, s=2)\n\n");
    printf("Method       Collisions    Max Probe Length\n");
    printf("--------------------------------------------\n");

    int m = 101, s = 2;
    int dist_div[MAX_CAP], dist_mid[MAX_CAP], dist_fold[MAX_CAP];

    build_table(m, s, hash_division, dist_div);
    printf("%-12s %-13lld %d\n", "Division", collisions, max_probe);

    build_table(m, s, hash_midsquare, dist_mid);
    printf("%-12s %-13lld %d\n", "Mid-Square", collisions, max_probe);

    build_table(m, s, hash_folding, dist_fold);
    printf("%-12s %-13lld %d\n", "Folding", collisions, max_probe);

    print_distribution("Division", dist_div, m);
    print_distribution("Mid-Square", dist_mid, m);
    print_distribution("Folding", dist_fold, m);

    // ---- Tajriba 3: xesh qidirish va ikkilik qidirish ----
    build_table(m, s, hash_division, dist);      // jadvalni bo'lish usuli bilan qayta quramiz

    long long sorted_ids[MAX_STUDENTS];
    for (int i = 0; i < n_students; i++) sorted_ids[i] = students[i].id;
    qsort(sorted_ids, n_students, sizeof(long long), cmp_ll);

    srand((unsigned)time(NULL));
    long long key = students[rand() % n_students].id;

    int hi = hash_search(m, s, hash_division, key);
    int bi = binary_search_id(sorted_ids, n_students, key);

    printf("\n[Experiment 3] Search Performance\n\n");
    printf("Qidirilgan talaba raqami: %lld\n", key);
    if (hi >= 0) {
        Student *st = &students[hi];
        printf("Hash natijasi  : %s, Korean=%d English=%d Math=%d Total=%d\n",
               st->name, st->korean, st->english, st->math,
               st->korean + st->english + st->math);
    }
    if (bi >= 0) printf("Binary natijasi: topildi, ID=%lld\n", sorted_ids[bi]);

    volatile long long sink = 0;     // kompilyator siklni o'chirib yubormasligi uchun

    clock_t t0 = clock();
    for (long i = 0; i < REPEAT; i++) sink += hash_search(m, s, hash_division, key);
    clock_t t1 = clock();
    double hash_ms = (double)(t1 - t0) * 1000.0 / CLOCKS_PER_SEC;

    t0 = clock();
    for (long i = 0; i < REPEAT; i++) sink += binary_search_id(sorted_ids, n_students, key);
    t1 = clock();
    double bin_ms = (double)(t1 - t0) * 1000.0 / CLOCKS_PER_SEC;

    printf("\nSearches : %d\n\n", REPEAT);
    printf("Method           Total Time(ms)   Average Time(ns)\n");
    printf("-------------------------------------------------\n");
    printf("%-16s %-16.3f %.2f\n", "Hash Search", hash_ms, hash_ms * 1e6 / REPEAT);
    printf("%-16s %-16.3f %.2f\n", "Binary Search", bin_ms, bin_ms * 1e6 / REPEAT);

    return 0;
}
