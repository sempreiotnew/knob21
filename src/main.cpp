/*
 * SPDX-FileCopyrightText: 2024-2025 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: CC0-1.0
 */

#include <Arduino.h>
#include <esp_display_panel.hpp>
#include <lvgl.h>
#include "lvgl_v8_port.h"

#include <ESP_Knob.h>
#include <Button.h>
#include <ui_interface/ui_interface.h>
#include <NimBLEDevice.h>
#include <ble/nimble.h>

// static NimBLEAdvertisedDevice* targetDevice = nullptr;
static const NimBLEAdvertisedDevice* targetDevice = nullptr;
static NimBLEClient* client = nullptr;
float temperature = 0, pressure = 0, humidity = 0, iaq = 0, gasResistance = 0, co2 = 0, voc = 0;

lv_obj_t *labelTemperature;
lv_obj_t *labelHumidity;
lv_obj_t *labelPressure;
lv_obj_t *labelIAQ;
lv_obj_t *labelGasResistance;


/**
/* To use the built-in examples and demos of LVGL uncomment the includes below respectively.
 * You also need to copy `lvgl/examples` to `lvgl/src/examples`. Similarly for the demos `lvgl/demos` to `lvgl/src/demos`.
 */
// #include <demos/lv_demos.h>
// #include <examples/lv_examples.h>

#define GPIO_NUM_KNOB_PIN_A     6
#define GPIO_NUM_KNOB_PIN_B     5
#define GPIO_BUTTON_PIN         GPIO_NUM_0

using namespace esp_panel::drivers;
using namespace esp_panel::board;



void notifyCallback(
    NimBLERemoteCharacteristic* characteristic,
    uint8_t* data,
    size_t length,
    bool isNotify
) {
    Serial.print("📩 Notification");
    
    String msg = String((char*)data).substring(0, length);

    Serial.println("📩 Received: " + msg);

    // Parse fields
    

    int tIndex = msg.indexOf("T:");
    int hIndex = msg.indexOf("H:");
    int pIndex = msg.indexOf("P:");
    int gasResistanceIndex = msg.indexOf("GR:");
    int co2Index = msg.indexOf("CO2:");
    int vocIndex = msg.indexOf("VOC:");
    int iaqIndex = msg.indexOf("IAQ:");

    if (tIndex != -1) {
        temperature = msg.substring(tIndex + 2, msg.indexOf(",", tIndex)).toFloat();
    }
    if (hIndex != -1) {
        humidity = msg.substring(hIndex + 2, msg.indexOf(",", hIndex)).toFloat();
    }
    if (pIndex != -1) {
        pressure = msg.substring(pIndex + 2, msg.indexOf(",", pIndex)).toFloat();
    }
    if (gasResistanceIndex != -1) {
        gasResistance = msg.substring(gasResistanceIndex + 3, msg.indexOf(",", gasResistanceIndex)).toFloat();
    }
    if (co2Index != -1) {
        co2 = msg.substring(co2Index + 4, msg.indexOf(",", co2Index)).toFloat();
    }
    if (vocIndex != -1) {
        voc = msg.substring(vocIndex + 4, msg.indexOf(",", vocIndex)).toFloat();
    }
    if (iaqIndex != -1) {
        iaq = msg.substring(iaqIndex + 4).toFloat();
    }

    

    lvgl_port_lock(-1);
    char buf[32];
    snprintf(buf, sizeof(buf), "Temp: %.2f C", temperature);
    lv_label_set_text(labelTemperature, buf);

    snprintf(buf, sizeof(buf), "Hum: %.2f %%", humidity);
    lv_label_set_text(labelHumidity, buf);

    snprintf(buf, sizeof(buf), "Pres: %.2f Pa" , pressure);
    lv_label_set_text(labelPressure, buf);

    snprintf(buf, sizeof(buf), "R: %.2f Ohm", gasResistance);
    lv_label_set_text(labelGasResistance, buf);

    snprintf(buf, sizeof(buf), "IAQ: %.2f", iaq);
    lv_label_set_text(labelIAQ, buf);
    lvgl_port_unlock();
    Serial.printf("✅ Parsed -> Temp: %.2f  Hum: %.2f Press %2.f Gas R %2.f IAQ: %.2f\n", temperature, humidity, pressure, gasResistance, iaq);
}



/*Knob event definition*/
ESP_Knob *knob;
void onKnobLeftEventCallback(int count, void *usr_data)
{
    // Serial.printf("Detect left event, count is %d\n", count);
    lvgl_port_lock(-1);
    // LVGL_knob_event((void*)KNOB_LEFT);
    lvgl_port_unlock();
}

void onKnobRightEventCallback(int count, void *usr_data)
{
    // Serial.printf("Detect right event, count is %d\n", count);
    lvgl_port_lock(-1);
    // LVGL_knob_event((void*)KNOB_RIGHT);
    lvgl_port_unlock();
}

static void SingleClickCb(void *button_handle, void *usr_data) {
    // Serial.println("Button Single Click");
    lvgl_port_lock(-1);
    // LVGL_button_event((void*)BUTTON_SINGLE_CLICK);
    lvgl_port_unlock();
}

static void DoubleClickCb(void *button_handle, void *usr_data)
{
    // Serial.println("Button Double Click");
}

static void LongPressStartCb(void *button_handle, void *usr_data) {
    // Serial.println("Button Long Press Start");
    lvgl_port_lock(-1);
    // LVGL_button_event((void*)BUTTON_LONG_PRESS_START);
    lvgl_port_unlock();
}

void setup()
{
    Serial.begin(115200);

    Serial.println("Initializing board");
    Board *board = new Board();
    board->init();
#if LVGL_PORT_AVOID_TEARING_MODE
    auto lcd = board->getLCD();
    // When avoid tearing function is enabled, the frame buffer number should be set in the board driver
    lcd->configFrameBufferNumber(LVGL_PORT_DISP_BUFFER_NUM);
#if ESP_PANEL_DRIVERS_BUS_ENABLE_RGB && CONFIG_IDF_TARGET_ESP32S3
    auto lcd_bus = lcd->getBus();
    /**
     * As the anti-tearing feature typically consumes more PSRAM bandwidth, for the ESP32-S3, we need to utilize the
     * "bounce buffer" functionality to enhance the RGB data bandwidth.
     * This feature will consume `bounce_buffer_size * bytes_per_pixel * 2` of SRAM memory.
     */
    if (lcd_bus->getBasicAttributes().type == ESP_PANEL_BUS_TYPE_RGB) {
        static_cast<BusRGB *>(lcd_bus)->configRGB_BounceBufferSize(lcd->getFrameWidth() * 10);
    }
#endif
#endif
    assert(board->begin());

    Serial.println("Initializing LVGL");
    lvgl_port_init(board->getLCD(), board->getTouch());

    /*knob initialization*/
    Serial.println("Initialize Knob device");
    knob = new ESP_Knob(GPIO_NUM_KNOB_PIN_A, GPIO_NUM_KNOB_PIN_B);
    knob->begin();
    knob->attachLeftEventCallback(onKnobLeftEventCallback);
    knob->attachRightEventCallback(onKnobRightEventCallback);

    Serial.println("Initialize Button device");
    Button *btn = new Button(GPIO_BUTTON_PIN, false);
    btn->attachSingleClickEventCb(&SingleClickCb, NULL);
    btn->attachDoubleClickEventCb(&DoubleClickCb, NULL);
    btn->attachLongPressStartEventCb(&LongPressStartCb, NULL);

    delay(5000);
    
    
    startBLEScan();

    Serial.println("Creating UI");
    /* Lock the mutex due to the LVGL APIs are not thread-safe */
    lvgl_port_lock(-1);
    ui_create_water_background();

    labelGasResistance = lv_label_create(lv_scr_act());
    lv_label_set_text(labelGasResistance, "Gas R: --");
    lv_obj_set_style_text_font(labelGasResistance, &lv_font_montserrat_30, 0);
    // lv_obj_align(labelGasResistance, LV_ALIGN_CENTER, 0, -40);
        
    labelTemperature = lv_label_create(lv_scr_act());
    lv_label_set_text(labelTemperature, "Temp: --");
    lv_obj_set_style_text_font(labelTemperature, &lv_font_montserrat_30, 0);
    // lv_obj_align(labelTemperature, LV_ALIGN_CENTER, 0, -20);

    labelHumidity = lv_label_create(lv_scr_act());
    lv_label_set_text(labelHumidity, "Hum: --");
    lv_obj_set_style_text_font(labelHumidity, &lv_font_montserrat_30, 0);
    // lv_obj_align(labelHumidity, LV_ALIGN_CENTER, 0, 20);

    labelPressure = lv_label_create(lv_scr_act());
    lv_label_set_text(labelPressure, "Press: --");
    lv_obj_set_style_text_font(labelPressure, &lv_font_montserrat_30, 0);
    // lv_obj_align(labelPressure, LV_ALIGN_CENTER, 0, 60);

    labelIAQ = lv_label_create(lv_scr_act());
    lv_label_set_text(labelIAQ, "IAQ: --");
    lv_obj_set_style_text_font(labelIAQ, &lv_font_montserrat_30, 0);
    // lv_obj_align(labelIAQ, LV_ALIGN_CENTER, 0, 80);


    int yStart = -80;   // first label offset from center
    int spacing = 40;   // vertical space between labels

    lv_obj_align(labelGasResistance, LV_ALIGN_CENTER, 0, yStart);
    lv_obj_align(labelTemperature, LV_ALIGN_CENTER, 0, yStart + spacing);
    lv_obj_align(labelHumidity, LV_ALIGN_CENTER, 0, yStart + spacing*2);
    lv_obj_align(labelPressure, LV_ALIGN_CENTER, 0, yStart + spacing*3);
    lv_obj_align(labelIAQ, LV_ALIGN_CENTER, 0, yStart + spacing*4);



    /* Release the mutex */
    lvgl_port_unlock();
}

void loop()
{   
    targetDevice = getTargetDevice();
    if (targetDevice != nullptr && (client == nullptr || !client->isConnected())) {
        client = connectToServer(notifyCallback);
    } 
    delay(1000);
}
