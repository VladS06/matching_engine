package com.matchingengine.services;
import org.springframework.stereotype.Service;
import jakarta.annotation.PostConstruct;

@Service
public class MatchingEngine {
    static{
        System.loadLibrary("engine");
    }
    public native void initEngine();
    public native void sendOrder(long id, long price, int quantity, int side);
    public native void matchOrders();
    public native String getOrderBook();
    @PostConstruct
        public void startEngine() {
            System.out.println("[SPRING BOOT] Initializing C Matching Engine...");
            initEngine();
        }

}
