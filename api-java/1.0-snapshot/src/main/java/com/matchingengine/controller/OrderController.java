package com.matchingengine.controller;
import com.matchingengine.services.MatchingEngine;

import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.web.bind.annotation.*;

@RestController
@RequestMapping("/api/orders")
public class OrderController {

    private final MatchingEngine engine;

    @Autowired
    public OrderController(MatchingEngine engine) {
        this.engine = engine;
    }

    public static class OrderRequest {
        public long id;
        public long price;
        public int quantity;
        public int side; // 0 for BUY, 1 for SELL
    }

    @PostMapping("/send")
    public String receiveOrder(@RequestBody OrderRequest order) {
        // Send to C
        engine.sendOrder(order.id, order.price, order.quantity, order.side);

        // Match
        engine.matchOrders();

        return "Order " + order.id + " submitted to the matching engine successfully.\n";
    }
    @GetMapping("/book")
    public String viewBook() {
        return engine.getOrderBook();
    }
}