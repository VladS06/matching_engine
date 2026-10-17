package com.matchingengine.services;
import org.springframework.stereotype.Service;
import jakarta.annotation.PostConstruct;
import jakarta.annotation.PreDestroy;

import java.nio.ByteBuffer;
import java.nio.ByteOrder;

@Service
public class MatchingEngine {
    private ByteBuffer buffer;
    static{
        System.loadLibrary("engine");
    }
    public native void initEngine();
    public native void sendOrder(long id, long price, int quantity, int side);
    public native void matchOrders();
    public native void destroyEngine();
    public native void serializeToBuffer(ByteBuffer buffer);
    @PostConstruct
        public void startEngine() {
        this.buffer = ByteBuffer.allocateDirect(8192).order(ByteOrder.nativeOrder());
        System.out.println("[SPRING BOOT] Initializing C Matching Engine...");
            initEngine();
        }

    @PreDestroy
        public void stopEngine() {
        System.out.println("[SPRING BOOT] C Matching Engine has been stopped.");
        destroyEngine();
    }
    public String getOrderBook() {
        buffer.position(0);
        serializeToBuffer(buffer);
        buffer.position(0);

        StringBuilder sb = new StringBuilder();
        sb.append("{\"bids\":[");

        int bidsCount = buffer.getInt();

        for(int i = 0; i < bidsCount; i++){
            long id = buffer.getLong();
            long price = buffer.getLong();
            int qty = buffer.getInt();
            sb.append("{\"id\":").append(id).append(",\"price\":").append(price).append(",\"qty\":").append(qty).append("},");
        }
        if(bidsCount > 0)
            sb.deleteCharAt(sb.length()-1);
        sb.append("],\"asks\":[");

        int asksCount = buffer.getInt();
        for(int i = 0; i < asksCount; i++){
            long id = buffer.getLong();
            long price = buffer.getLong();
            int qty = buffer.getInt();
            sb.append("{\"id\":").append(id).append(",\"price\":").append(price).append(",\"qty\":").append(qty).append("},");
        }
        if(asksCount > 0)
            sb.deleteCharAt(sb.length()-1);
        sb.append("]}");
        return sb.toString();
    }


}
