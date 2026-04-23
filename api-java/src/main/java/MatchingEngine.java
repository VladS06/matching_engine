public class MatchingEngine {
    static{
        System.loadLibrary("engine");
    }
    public native void initEngine();
    public native void sendOrder(long id, long price, int quantity, int side);
    public native void matchOrders();
    public static void main(String[] args) {
        MatchingEngine engine = new MatchingEngine();
        System.out.println("[JAVA] Booting up C Engine...");
        engine.initEngine();

        System.out.println("[JAVA] Sending Buy Order down to C...");
        engine.sendOrder(1, 15060, 10, 0); // 0 = BUY

        System.out.println("[JAVA] Sending Sell Order down to C...");
        engine.sendOrder(2, 15060, 10, 1); // 1 = SELL

        System.out.println("[JAVA] Telling C to execute matching...");
        engine.matchOrders();
    }
}
