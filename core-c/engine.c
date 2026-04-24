#include <stdio.h>
#include <stdlib.h>
#include <jni.h>
#include "MatchingEngine.h"


typedef enum {
    BUY = 0,
    SELL = 1
}OrderSide;

typedef struct {
    u_int64_t order_id;
    u_int64_t price;
    u_int64_t quantity;
    OrderSide side;
}Order;

typedef struct OrderNode {
    Order order;
    struct OrderNode* next;
    struct OrderNode* prev;
} OrderNode;

typedef struct {
    OrderNode* bids_head; // points to the highest bid
    OrderNode* asks_head; // points to the lowest ask
}OrderBook;

OrderBook* global_book = NULL;


OrderBook* create_order_book() {
    OrderBook* book = (OrderBook*)malloc(sizeof(OrderBook));
    book->bids_head = NULL;
    book->asks_head = NULL;
    return book;

}

OrderNode* create_order_node(uint64_t id, uint64_t price, uint32_t qty, OrderSide side) {
    OrderNode* new_node = (OrderNode*)malloc(sizeof(OrderNode));
    new_node->order.order_id = id;
    new_node->order.price = price;
    new_node->order.quantity = qty;
    new_node->order.side = side;

    new_node->next = NULL;
    new_node->prev = NULL;

    return new_node;
}

void insert_order(OrderBook* order_book, OrderNode* new_node) {
    if (new_node->order.side == BUY) {
        OrderNode* current = order_book->bids_head;
        OrderNode* previous = NULL;
        while (current != NULL && current -> order.price >= new_node->order.price) {
            previous = current;
            current = current->next;
        }

        new_node->next = current;
        new_node->prev = previous;

        if (previous == NULL) {
            order_book->bids_head = new_node;
        } else {
            previous->next = new_node;
        }

        if (current != NULL) {
            current->prev = new_node;
        }
    }
    else {
        OrderNode* current = order_book->asks_head;
        OrderNode* previous = NULL;
        while (current != NULL && current -> order.price <= new_node->order.price) {
            previous = current;
            current = current->next;
        }

        new_node->next = current;
        new_node->prev = previous;

        if (previous == NULL) {
            order_book->asks_head = new_node;
        } else {
            previous->next = new_node;
        }

        if (current != NULL) {
            current->prev = new_node;
        }

    }
}

void match_orders(OrderBook* book) {
    while (book->bids_head != NULL && book->asks_head != NULL &&
           book->bids_head->order.price >= book->asks_head->order.price) {
        OrderNode* top_bid = book->bids_head;
        OrderNode* top_ask = book->asks_head;

        uint32_t trade_qty = (top_bid->order.quantity < top_ask->order.quantity) ?
                              top_bid->order.quantity : top_ask->order.quantity;

        uint64_t trade_price = top_ask->order.price;

        printf(">>> [EXECUTION] Trade matched: %u shares @ %llu cents (Buyer ID: %llu, Seller ID: %llu)\n",
                trade_qty, trade_price, top_bid->order.order_id, top_ask->order.order_id);
        top_bid->order.quantity -= trade_qty;
        top_ask->order.quantity -= trade_qty;
        if (top_bid->order.quantity == 0) {
            book->bids_head = top_bid->next;
            if (book->bids_head != NULL) {
                book->bids_head->prev = NULL;
            }
            free(top_bid);
        }
        if (top_ask->order.quantity == 0) {
            book->asks_head = top_ask->next;
            if (book->asks_head != NULL) {
                book->asks_head->prev = NULL;
            }
            free(top_ask);
        }
           }
}

void print_book(OrderBook* book) {
    printf("\n=== TERMINAL ORDER BOOK ===\n");
    printf("--- ASKS (Sellers) ---\n");
    OrderNode* current = book->asks_head;
    while (current != NULL) {
        printf("  [ID: %llu] Sell %u @ %llu cents\n", current->order.order_id, current->order.quantity, current->order.price);
        current = current->next;
    }
    printf("\n--- BIDS (Buyers) ---\n");
    current = book->bids_head;
    while (current != NULL) {
        printf("  [ID: %llu] Buy %u @ %llu cents\n", current->order.order_id, current->order.quantity, current->order.price);
        current = current->next;
    }
    printf("===========================\n\n");
}

JNIEXPORT void JNICALL Java_com_matchingengine_services_MatchingEngine_initEngine(JNIEnv *env, jobject obj) {
    if (global_book == NULL) {
        global_book = create_order_book();
        printf("[C ENGINE] Order Book initialized in memory.\n");
        fflush(stdout);
    }
}

JNIEXPORT void JNICALL Java_com_matchingengine_services_MatchingEngine_sendOrder(JNIEnv *env, jobject obj, jlong id, jlong price, jint qty, jint side) {
    OrderNode* new_node = create_order_node((uint64_t)id, (uint64_t)price, (uint32_t)qty, (OrderSide)side);
    insert_order(global_book, new_node);
    printf("[C ENGINE] Inserted Order ID %ld into memory.\n", id);
    fflush(stdout);
}

JNIEXPORT void JNICALL Java_com_matchingengine_services_MatchingEngine_matchOrders(JNIEnv *env, jobject obj) {
    match_orders(global_book);
    fflush(stdout);
}