#pragma
#include <NimBLEDevice.h>

NimBLEAdvertisedDevice* getTargetDevice();
void startBLEScan();
NimBLEClient* connectToServer(NimBLERemoteCharacteristic::notify_callback notifyCallback);