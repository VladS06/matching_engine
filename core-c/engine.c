#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <jni.h>
#include <string.h>
#include <stdint.h>
#include "MatchingEngine.h"

#define MAX_ORDERS 1000000
typedef unsigned int uint;


typedef enum {
    BUY = 0,
    SELL = 1
}OrderSide;


typedef struct {
    uint64_t order_id;
    uint64_t price;
    uint32_t quantity;
    OrderSide side;
}Order;

typedef struct{
    Order order;
    uint32_t prev;
    uint32_t next;
} OrderNode;

OrderNode pool[MAX_ORDERS];
uint32_t firstEmpty;


void init_arena() {
    for (uint32_t i = 0 ; i < MAX_ORDERS - 1; i++) {
        pool[i].next = i+1;
    }
    pool[MAX_ORDERS - 1].next = UINT32_MAX;
    firstEmpty = 0;
}

uint32_t allocate_node() {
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
}OrderBook;

void init_order_book(OrderBook* book) {
    book->bids_head_index = UINT32_MAX;
    book->asks_head_index = UINT32_MAX;

}

typedef struct {
    char* buffer;
    size_t length;
    size_t capacity;
} StringBuilder;

StringBuilder* sb_create() {
    StringBuilder* sb = malloc(sizeof(StringBuilder));
    sb->capacity = 256;
    sb->length = 0;
    sb->buffer = malloc(sb->capacity);
    sb->buffer[0] = '\0';
    return sb;
}

void sb_append(StringBuilder* sb, const char* str) {
    size_t str_len = strlen(str);
    if (sb->length + str_len + 1 > sb->capacity){
        do {
            sb->capacity *= 2;
        }while (sb->length + str_len + 1 > sb->capacity);
        sb->buffer = realloc(sb->buffer, sb->capacity);
    }
    memcpy(sb->buffer + sb->length, str, str_len);
    sb->length += str_len;
    sb->buffer[sb->length] = '\0';
}
OrderBook global_book;

void sb_free(StringBuilder* sb) {
    free(sb->buffer);
    free(sb);
}

void insert_order(OrderBook* order_book, uint32_t new_node_index) {
    if (pool[new_node_index].order.side == BUY) {
        uint32_t current = order_book->bids_head_index;
        uint32_t previous= UINT32_MAX;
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
    }
    else {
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

        printf(">>> [EXECUTION] Trade matched: %"PRIu32" shares @ %"PRIu64" cents (Buyer ID: %"PRIu64", Seller ID: %"PRIu64")\n",
                trade_qty, trade_price, pool[top_bid_index].order.order_id, pool[top_ask_index].order.order_id);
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
        printf("  [ID: %" PRIu64 "] Sell %" PRIu32 " @ %"PRIu64" cents\n", pool[current_index].order.order_id, pool[current_index].order.quantity, pool[current_index].order.price);
        current_index = pool[current_index].next;
    }
    printf("\n--- BIDS (Buyers) ---\n");
    current_index = book->bids_head_index;
    while (current_index != UINT32_MAX) {
        printf("  [ID: %" PRIu64 "] Buy %" PRIu32 " @ %"PRIu64" cents\n", pool[current_index].order.order_id, pool[current_index].order.quantity, pool[current_index].order.price);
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
    match_orders(&  global_book);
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

size_t write_side_to_buffer(char* buffer, size_t capacity, uint32_t head_index) {
    char* count_tape_head = buffer;
    uint32_t order_count = 0;

    buffer += 4;
    size_t bytes_written = 4;

    uint32_t current_index = head_index;
    while (current_index != UINT32_MAX) {
        if (bytes_written + 20 > capacity) {
            break;
        }
        *((uint64_t*)buffer) = pool[current_index].order.order_id;
        buffer += 8;
        *((uint64_t*)buffer) = pool[current_index].order.price;
        buffer += 8;
        *((uint32_t*)buffer) = pool[current_index].order.quantity;
        buffer += 4;
        order_count++;
        bytes_written += 20;
        current_index = pool[current_index].next;
    }
    *((uint32_t*)count_tape_head) = order_count;

    return bytes_written;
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
    size_t asks_bytes_written = write_side_to_buffer(raw_buffer,buffer_capacity, global_book.asks_head_index);
    raw_buffer += asks_bytes_written;
    buffer_capacity -= asks_bytes_written;
}
