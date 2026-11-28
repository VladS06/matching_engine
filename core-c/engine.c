#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifndef BENCHMARK
#include <jni.h>
#include "MatchingEngine.h"
#endif

#define MAX_ORDERS 1000000
typedef unsigned int uint;

typedef enum {
    BUY = 0,
    SELL = 1
} OrderSide;

typedef struct {
    uint64_t order_id;
    uint64_t price;
    uint32_t quantity;
    OrderSide side;
} Order;

typedef struct {
    Order order;
    uint32_t prev;
    uint32_t next;
} OrderNode;

OrderNode pool[MAX_ORDERS];
uint32_t firstEmpty;

void init_arena(void) {
    for (uint32_t i = 0; i < MAX_ORDERS - 1; i++) {
        pool[i].next = i + 1;
    }
    pool[MAX_ORDERS - 1].next = UINT32_MAX;
    firstEmpty = 0;
}

uint32_t allocate_node(void) {
    if (firstEmpty == UINT32_MAX) {
        return UINT32_MAX;
    }
    uint32_t index = firstEmpty;
    firstEmpty = pool[index].next;
    return index;
}

void free_node(uint32_t index) {
    if (pool[index].order.order_id == 0)
        return;
    pool[index].next = firstEmpty;
    pool[index].order.order_id = 0;
    firstEmpty = index;
}

typedef struct {
    uint32_t bids_head_index;
    uint32_t asks_head_index;
} OrderBook;

OrderBook global_book;

void init_order_book(OrderBook* book) {
    book->bids_head_index = UINT32_MAX;
    book->asks_head_index = UINT32_MAX;
}

typedef struct {
    char* buffer;
    size_t length;
    size_t capacity;
} StringBuilder;

StringBuilder* sb_create(void) {
    StringBuilder* sb = malloc(sizeof(StringBuilder));
    sb->capacity = 256;
    sb->length = 0;
    sb->buffer = malloc(sb->capacity);
    sb->buffer[0] = '\0';
    return sb;
}

void sb_append(StringBuilder* sb, const char* str) {
    size_t str_len = strlen(str);
    if (sb->length + str_len + 1 > sb->capacity) {
        do {
            sb->capacity *= 2;
        } while (sb->length + str_len + 1 > sb->capacity);
        sb->buffer = realloc(sb->buffer, sb->capacity);
    }
    memcpy(sb->buffer + sb->length, str, str_len);
    sb->length += str_len;
    sb->buffer[sb->length] = '\0';
}

void sb_free(StringBuilder* sb) {
    free(sb->buffer);
    free(sb);
}

void insert_order(OrderBook* order_book, uint32_t new_node_index) {
    if (pool[new_node_index].order.side == BUY) {
        uint32_t current = order_book->bids_head_index;
        uint32_t previous = UINT32_MAX;
        while (current != UINT32_MAX && pool[current].order.price >= pool[new_node_index].order.price) {
            previous = current;
            current = pool[current].next;
        }
        pool[new_node_index].next = current;
        pool[new_node_index].prev = previous;

        if (previous == UINT32_MAX) {
            order_book->bids_head_index = new_node_index;
        } else {
            pool[previous].next = new_node_index;
        }

        if (current != UINT32_MAX) {
            pool[current].prev = new_node_index;
        }
    } else {
        uint32_t current = order_book->asks_head_index;
        uint32_t previous = UINT32_MAX;
        while (current != UINT32_MAX && pool[current].order.price <= pool[new_node_index].order.price) {
            previous = current;
            current = pool[current].next;
        }

        pool[new_node_index].next = current;
        pool[new_node_index].prev = previous;

        if (previous == UINT32_MAX) {
            order_book->asks_head_index = new_node_index;
        } else {
            pool[previous].next = new_node_index;
        }

        if (current != UINT32_MAX) {
            pool[current].prev = new_node_index;
        }
    }
}

void match_orders(OrderBook* book) {
    while (book->bids_head_index != UINT32_MAX && book->asks_head_index != UINT32_MAX &&
           pool[book->bids_head_index].order.price >= pool[book->asks_head_index].order.price) {
        uint32_t top_bid_index = book->bids_head_index;
        uint32_t top_ask_index = book->asks_head_index;

        uint32_t trade_qty = (pool[top_bid_index].order.quantity < pool[top_ask_index].order.quantity) ?
                              pool[top_bid_index].order.quantity : pool[top_ask_index].order.quantity;

        uint64_t trade_price = pool[top_ask_index].order.price;

#ifndef BENCHMARK
        printf(">>> [EXECUTION] Trade matched: %" PRIu32 " shares @ %" PRIu64 " cents (Buyer ID: %" PRIu64 ", Seller ID: %" PRIu64 ")\n",
               trade_qty, trade_price, pool[top_bid_index].order.order_id, pool[top_ask_index].order.order_id);
#endif
        (void)trade_price;

        pool[top_bid_index].order.quantity -= trade_qty;
        pool[top_ask_index].order.quantity -= trade_qty;
        if (pool[top_bid_index].order.quantity == 0) {
            book->bids_head_index = pool[top_bid_index].next;
            if (book->bids_head_index != UINT32_MAX) {
                pool[book->bids_head_index].prev = UINT32_MAX;
            }
            free_node(top_bid_index);
        }
        if (pool[top_ask_index].order.quantity == 0) {
            book->asks_head_index = pool[top_ask_index].next;
            if (book->asks_head_index != UINT32_MAX) {
                pool[book->asks_head_index].prev = UINT32_MAX;
            }
            free_node(top_ask_index);
        }
    }
}

void print_book(OrderBook* book) {
    printf("\n=== TERMINAL ORDER BOOK ===\n");
    printf("--- ASKS (Sellers) ---\n");
    uint32_t current_index = book->asks_head_index;
    while (current_index != UINT32_MAX) {
        printf("  [ID: %" PRIu64 "] Sell %" PRIu32 " @ %" PRIu64 " cents\n",
               pool[current_index].order.order_id, pool[current_index].order.quantity, pool[current_index].order.price);
        current_index = pool[current_index].next;
    }
    printf("\n--- BIDS (Buyers) ---\n");
    current_index = book->bids_head_index;
    while (current_index != UINT32_MAX) {
        printf("  [ID: %" PRIu64 "] Buy %" PRIu32 " @ %" PRIu64 " cents\n",
               pool[current_index].order.order_id, pool[current_index].order.quantity, pool[current_index].order.price);
        current_index = pool[current_index].next;
    }
    printf("===========================\n\n");
}

void serialize_list(StringBuilder* sb, uint32_t head_index) {
    uint32_t current_index = head_index;
    char temp[128];

    while (current_index != UINT32_MAX) {
        snprintf(temp, sizeof(temp),
                 "{\"id\": %" PRIu64 ", \"price\": %" PRIu64 ", \"qty\": %" PRIu32 "}",
                 pool[current_index].order.order_id, pool[current_index].order.price, pool[current_index].order.quantity);
        sb_append(sb, temp);
        current_index = pool[current_index].next;
        if (current_index != UINT32_MAX) {
            sb_append(sb, ",");
        }
    }
}

size_t write_side_to_buffer(char* buffer, size_t capacity, uint32_t head_index) {
    if (capacity < sizeof(uint32_t)) {
        return 0;
    }
    char* count_tape_head = buffer;
    uint32_t order_count = 0;

    buffer += 4;
    size_t bytes_written = 4;

    uint32_t current_index = head_index;
    while (current_index != UINT32_MAX) {
        if (bytes_written + 20 > capacity) {
            break;
        }
        memcpy(buffer, &pool[current_index].order.order_id, sizeof(uint64_t));
        buffer += 8;
        memcpy(buffer, &pool[current_index].order.price, sizeof(uint64_t));
        buffer += 8;
        memcpy(buffer, &pool[current_index].order.quantity, sizeof(uint32_t));
        buffer += 4;
        order_count++;
        bytes_written += 20;
        current_index = pool[current_index].next;
    }
    memcpy(count_tape_head, &order_count, sizeof(uint32_t));

    return bytes_written;
}

#ifndef BENCHMARK

JNIEXPORT void JNICALL Java_com_matchingengine_services_MatchingEngine_initEngine(JNIEnv *env, jobject obj) {
    init_arena();
    init_order_book(&global_book);
    printf("[C ENGINE] Order Book initialized in memory.\n");
    fflush(stdout);
}

JNIEXPORT void JNICALL Java_com_matchingengine_services_MatchingEngine_sendOrder(JNIEnv *env, jobject obj, jlong id, jlong price, jint qty, jint side) {
    uint32_t new_node_index = allocate_node();
    if (new_node_index == UINT32_MAX) {
        printf("[C ENGINE] Failed to allocate memory for new order.\n");
        fflush(stdout);
        return;
    }
    pool[new_node_index].order.order_id = (uint64_t)id;
    pool[new_node_index].order.price = (uint64_t)price;
    pool[new_node_index].order.quantity = (uint32_t)qty;
    pool[new_node_index].order.side = (OrderSide)side;
    insert_order(&global_book, new_node_index);
    printf("[C ENGINE] Inserted Order ID %ld into memory.\n", id);
    fflush(stdout);
}

JNIEXPORT void JNICALL Java_com_matchingengine_services_MatchingEngine_matchOrders(JNIEnv *env, jobject obj) {
    match_orders(&global_book);
    fflush(stdout);
}

JNIEXPORT jstring JNICALL Java_com_matchingengine_services_MatchingEngine_getOrderBook(JNIEnv *env, jobject obj) {
    StringBuilder* sb = sb_create();
    sb_append(sb, "{\"bids\":[");
    serialize_list(sb, global_book.bids_head_index);
    sb_append(sb, "],\"asks\":[");
    serialize_list(sb, global_book.asks_head_index);
    sb_append(sb, "]}");
    jstring java_result = (*env)->NewStringUTF(env, sb->buffer);
    sb_free(sb);
    return java_result;
}

JNIEXPORT void JNICALL Java_com_matchingengine_services_MatchingEngine_destroyEngine(JNIEnv *env, jobject obj) {
    init_arena();
    init_order_book(&global_book);
}

JNIEXPORT void JNICALL Java_com_matchingengine_services_MatchingEngine_serializeToBuffer(JNIEnv *env, jobject obj, jobject buffer) {
    char* raw_buffer = (*env)->GetDirectBufferAddress(env, buffer);
    jlong buffer_capacity = (*env)->GetDirectBufferCapacity(env, buffer);
    if (raw_buffer == NULL || buffer_capacity <= 0) {
        return;
    }
    size_t bids_bytes_written = write_side_to_buffer(raw_buffer, buffer_capacity, global_book.bids_head_index);
    raw_buffer += bids_bytes_written;
    buffer_capacity -= bids_bytes_written;
    size_t asks_bytes_written = write_side_to_buffer(raw_buffer, buffer_capacity, global_book.asks_head_index);
    raw_buffer += asks_bytes_written;
    buffer_capacity -= asks_bytes_written;
}

#else

#define BENCH_TOTAL_ORDERS 1000000
#define BENCH_WARMUP_ORDERS 50000
#define CANCEL_WINDOW 512
#define LATENCY_BATCH 64

static uint64_t rng_state = 42ULL;

static inline uint64_t next_u64(void) {
    uint64_t z = (rng_state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

static inline uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

static int cmp_double(const void* a, const void* b) {
    double va = *(const double*)a;
    double vb = *(const double*)b;
    return (va > vb) - (va < vb);
}

typedef struct {
    uint32_t idx;
    uint64_t order_id;
} RingEntry;

static inline void cancel_if_active(OrderBook* book, RingEntry entry) {
    if (entry.idx == UINT32_MAX || pool[entry.idx].order.order_id != entry.order_id) {
        return;
    }
    uint32_t idx = entry.idx;
    uint32_t p = pool[idx].prev;
    uint32_t n = pool[idx].next;
    if (p != UINT32_MAX) {
        pool[p].next = n;
    } else if (pool[idx].order.side == BUY) {
        book->bids_head_index = n;
    } else {
        book->asks_head_index = n;
    }
    if (n != UINT32_MAX) {
        pool[n].prev = p;
    }
    free_node(idx);
}


int main(void) {
    init_arena();
    init_order_book(&global_book);

    Order* stream = malloc(sizeof(Order) * BENCH_TOTAL_ORDERS);
    uint32_t timed_count = BENCH_TOTAL_ORDERS - BENCH_WARMUP_ORDERS;
    size_t num_samples = timed_count / LATENCY_BATCH;
    double* sample_ns = malloc(sizeof(double) * num_samples);
    RingEntry active_ring[CANCEL_WINDOW];
    for (uint32_t i = 0; i < CANCEL_WINDOW; i++) {
        active_ring[i] = (RingEntry){.idx = UINT32_MAX, .order_id = 0};
    }

    if (!stream || !sample_ns) {
        fprintf(stderr, "Allocation failed\n");
        return 1;
    }

    for (uint32_t i = 0; i < BENCH_TOTAL_ORDERS; i++) {
        int offset = (int)(next_u64() % 41ULL) - 20;
        stream[i].order_id = (uint64_t)i + 1;
        stream[i].side = (OrderSide)(next_u64() & 1ULL);
        stream[i].price = (uint64_t)(10000 + offset);
        stream[i].quantity = 10;
    }

    // 1. Warm-up phase
    for (uint32_t i = 0; i < BENCH_WARMUP_ORDERS; i++) {
        uint32_t slot = i & (CANCEL_WINDOW - 1);
        cancel_if_active(&global_book, active_ring[slot]);
        uint32_t idx = allocate_node();
        pool[idx].order = stream[i];
        active_ring[slot] = (RingEntry){.idx = idx, .order_id = stream[i].order_id};
        insert_order(&global_book, idx);
        match_orders(&global_book);
    }

    // 2. Timed steady-state Insert + Match + Cancel churn
    uint64_t t_start = now_ns();
    for (size_t s = 0; s < num_samples; s++) {
        uint32_t base = BENCH_WARMUP_ORDERS + (uint32_t)(s * LATENCY_BATCH);
        uint64_t b_t0 = now_ns();
        for (uint32_t k = 0; k < LATENCY_BATCH; k++) {
            uint32_t i = base + k;
            uint32_t slot = i & (CANCEL_WINDOW - 1);
            cancel_if_active(&global_book, active_ring[slot]);
            uint32_t idx = allocate_node();
            pool[idx].order = stream[i];
            active_ring[slot] = (RingEntry){.idx = idx, .order_id = stream[i].order_id};
            insert_order(&global_book, idx);
            match_orders(&global_book);
        }
        uint64_t b_t1 = now_ns();
        sample_ns[s] = (double)(b_t1 - b_t0) / (double)LATENCY_BATCH;
    }
    uint64_t t_end = now_ns();

    uint32_t actual_processed = (uint32_t)(num_samples * LATENCY_BATCH);
    double total_sec = (double)(t_end - t_start) / 1e9;
    double throughput_ops = (double)actual_processed / total_sec;

    qsort(sample_ns, num_samples, sizeof(double), cmp_double);
    double p50_ns = sample_ns[num_samples / 2];
    double p99_ns = sample_ns[(size_t)(num_samples * 0.99)];

    // Populate 1,000 resting orders (500 bids + 500 asks) for realistic L2/L3 snapshot depth
    init_arena();
    init_order_book(&global_book);
    for (uint32_t i = 0; i < 1000; i++) {
        uint32_t idx = allocate_node();
        pool[idx].order.order_id = i + 1;
        pool[idx].order.side = (i < 500) ? BUY : SELL;
        pool[idx].order.price = (i < 500) ? (9990 - (i % 50)) : (10010 + (i % 50));
        pool[idx].order.quantity = 10;
        insert_order(&global_book, idx);
    }


    // 3. Zero-copy binary buffer serialization vs. dynamic JSON StringBuilder
    char* direct_buf = malloc(1024 * 1024);
    const int SNAPSHOT_ITERS = 10000;

    uint64_t bin_t0 = now_ns();
    size_t bin_bytes = 0;
    for (int k = 0; k < SNAPSHOT_ITERS; k++) {
        size_t b1 = write_side_to_buffer(direct_buf, 1024 * 1024, global_book.bids_head_index);
        size_t b2 = write_side_to_buffer(direct_buf + b1, 1024 * 1024 - b1, global_book.asks_head_index);
        bin_bytes = b1 + b2;
    }
    uint64_t bin_t1 = now_ns();

    uint64_t json_t0 = now_ns();
    size_t json_bytes = 0;
    for (int k = 0; k < SNAPSHOT_ITERS; k++) {
        StringBuilder* sb = sb_create();
        sb_append(sb, "{\"bids\":[");
        serialize_list(sb, global_book.bids_head_index);
        sb_append(sb, "],\"asks\":[");
        serialize_list(sb, global_book.asks_head_index);
        sb_append(sb, "]}");
        json_bytes = sb->length;
        sb_free(sb);
    }
    uint64_t json_t1 = now_ns();

    double bin_ns_per_call = (double)(bin_t1 - bin_t0) / SNAPSHOT_ITERS;
    double json_ns_per_call = (double)(json_t1 - json_t0) / SNAPSHOT_ITERS;

    printf("=== C Limit Order Book Benchmark (Apple M4 Pro, -O3 -DNDEBUG) ===\n");
    printf("Orders processed : %u (after %u warmup)\n", actual_processed, BENCH_WARMUP_ORDERS);
    printf("Throughput       : %.2f M orders/sec (total %.4f s)\n", throughput_ops / 1e6, total_sec);
    printf("Latency (p50)    : %.1f ns/order\n", p50_ns);
    printf("Latency (p99)    : %.1f ns/order\n", p99_ns);
    printf("Snapshot Binary  : %.1f ns/call (%zu bytes)\n", bin_ns_per_call, bin_bytes);
    printf("Snapshot JSON    : %.1f ns/call (%zu bytes) -> %.1fx speedup\n",
           json_ns_per_call, json_bytes, json_ns_per_call / bin_ns_per_call);
    fflush(stdout);

    free(direct_buf);
    free(sample_ns);
    free(stream);
    return 0;
}
#endif


