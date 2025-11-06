#include <NimBLEDevice.h>

#define SERVER_NAME "ESP32-NimBLE-Server"
#define SERVICE_UUID "12345678-0000-1000-8000-00805F9B34FB"
#define CHAR_UUID "12345678-0001-1000-8000-00805F9B34FB"


static const NimBLEAdvertisedDevice* targetDevice = nullptr;
static NimBLEClient* client = nullptr;


class ClientCallbacks : public NimBLEClientCallbacks {
    void onConnect(NimBLEClient* pclient) override {
        Serial.println("✅ Connected to server");
    }
    void onDisconnect(NimBLEClient* pclient, int reason) override {
        Serial.println("❌ Disconnected from server");
    }
};


class MyScanCallbacks : public NimBLEScanCallbacks {
public:
    void onResult(const NimBLEAdvertisedDevice* dev) override {
        Serial.print("🔍 Found device: ");
        Serial.println(dev->toString().c_str());

        if (dev->getName() == SERVER_NAME) {
            Serial.println("✅ Target server found!");
            targetDevice = dev;
            NimBLEDevice::getScan()->stop();
        }
    }

    void onScanEnd(const NimBLEScanResults results)  {
        Serial.println("SCAN END");
    }
};

const NimBLEAdvertisedDevice* getTargetDevice(){
    return targetDevice;
}

NimBLEClient* getClient(){
    return client;
}

void startBLEScan(){
    Serial.println("Starting BLE client...");
    NimBLEDevice::init("knob");

    NimBLEScan* scan = NimBLEDevice::getScan();
    scan->setScanCallbacks(new MyScanCallbacks());
    scan->setActiveScan(true);
    scan->setWindow(15);
    Serial.println("📡 Scanning...");
    // NimBLEDevice::getScan()->start(0, true, true);
    scan->start(0, false);   // NON-BLOCKING
}


NimBLEClient* connectToServer(NimBLERemoteCharacteristic::notify_callback notifyCallback) {
    Serial.println("🔗 Connecting...");
    client = NimBLEDevice::createClient();

    if(!client->connect(targetDevice)) {
        Serial.println("❌ Failed to connect!");
        return nullptr;
    }

    Serial.println("✅ Connected!");

    NimBLERemoteService* svc = client->getService(SERVICE_UUID);
    if (!svc) {
        Serial.println("❌ Service not found!");
        return nullptr;
    }

    NimBLERemoteCharacteristic* ch = svc->getCharacteristic("12345678-0001-1000-8000-00805F9B34FB");
    if (!ch) {
        Serial.println("❌ Characteristic not found!");
        return nullptr;
    }

    // Read value
    std::string value = ch->readValue();
    Serial.println("📥 Read: " + String(value.c_str()));

    // Write a message
    ch->writeValue("Hello back!");
    Serial.println("📤 Wrote: Hello back!");

    // ✅ SUBSCRIBE to notifications
    if (ch->canNotify()) {
        ch->subscribe(true, notifyCallback);
        Serial.println("📡 Subscribed for notifications");
    }

    return client;
}