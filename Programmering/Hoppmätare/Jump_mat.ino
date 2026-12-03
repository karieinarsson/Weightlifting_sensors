#include <SPI.h>
#include <Wire.h>
#include <lvgl.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

const int MAT_PIN = 7;

// =========================================================================
// 1. SKÄRM & TOUCH-DRIVRUTIN (Behöver inte ändras)
// =========================================================================
#define LCD_SCK 1
#define LCD_MOSI 2
#define LCD_CS 14
#define LCD_DC 15
#define LCD_RST 22
#define LCD_BL 23
#define TOUCH_SDA 18
#define TOUCH_SCL 19
#define TOUCH_RST 20

static uint8_t draw_buf[320 * 20 * 2];
uint8_t touchAddr = 0x63;

#if defined(LV_FONT_MONTSERRAT_36) && LV_FONT_MONTSERRAT_36
  #define STOR_FONT (&lv_font_montserrat_36)
  #define RESULTAT_SKALA 448
#else
  #define STOR_FONT LV_FONT_DEFAULT
  #define RESULTAT_SKALA 768
#endif

#if defined(LV_FONT_MONTSERRAT_24) && LV_FONT_MONTSERRAT_24
  #define MELLAN_FONT (&lv_font_montserrat_24)
#else
  #define MELLAN_FONT LV_FONT_DEFAULT
#endif

void lcdCmd(uint8_t cmd, const uint8_t *data = nullptr, size_t len = 0) {
  digitalWrite(LCD_DC, LOW); digitalWrite(LCD_CS, LOW);
  SPI.transfer(cmd);
  digitalWrite(LCD_CS, HIGH);
  if (len > 0) {
    digitalWrite(LCD_DC, HIGH); digitalWrite(LCD_CS, LOW);
    SPI.writeBytes(data, len);
    digitalWrite(LCD_CS, HIGH);
  }
}

void startaSkarmOchTouch() {
  pinMode(LCD_BL, OUTPUT); analogWrite(LCD_BL, 128);
  pinMode(LCD_CS, OUTPUT); pinMode(LCD_DC, OUTPUT); pinMode(LCD_RST, OUTPUT);
  digitalWrite(LCD_CS, HIGH);
  SPI.begin(LCD_SCK, -1, LCD_MOSI, LCD_CS);

  digitalWrite(LCD_RST, LOW); delay(10); digitalWrite(LCD_RST, HIGH); delay(120);
  SPI.beginTransaction(SPISettings(20000000, MSBFIRST, SPI_MODE0));
  lcdCmd(0x11); delay(120);
  const uint8_t d1[] = {0x98, 0x53}; lcdCmd(0xDF, d1, 2);
  const uint8_t d2[] = {0x23};       lcdCmd(0xB2, d2, 1);
  const uint8_t d3[] = {0x00, 0x47, 0x00, 0x6F}; lcdCmd(0xB7, d3, 4);
  const uint8_t d4[] = {0x1C, 0x1A, 0x55, 0x73, 0x63, 0xF0}; lcdCmd(0xBB, d4, 6);
  const uint8_t d5[] = {0x44, 0xA4}; lcdCmd(0xC0, d5, 2);
  const uint8_t d6[] = {0x16};       lcdCmd(0xC1, d6, 1);
  const uint8_t d7[] = {0x7D, 0x07, 0x14, 0x06, 0xCF, 0x71, 0x72, 0x77}; lcdCmd(0xC3, d7, 8);
  const uint8_t d8[] = {0x00, 0x00, 0xA0, 0x79, 0x0B, 0x0A, 0x16, 0x79, 0x0B, 0x0A, 0x16, 0x82}; lcdCmd(0xC4, d8, 12);
  const uint8_t d9[] = {0x3F,0x32,0x29,0x29,0x27,0x2B,0x27,0x28,0x28,0x26,0x25,0x17,0x12,0x0D,0x04,0x00,
                        0x3F,0x32,0x29,0x29,0x27,0x2B,0x27,0x28,0x28,0x26,0x25,0x17,0x12,0x0D,0x04,0x00}; lcdCmd(0xC8, d9, 32);
  const uint8_t d10[] = {0x60}; lcdCmd(0x36, d10, 1);
  const uint8_t d11[] = {0x05}; lcdCmd(0x3A, d11, 1);
  lcdCmd(0x21); lcdCmd(0x29);
  SPI.endTransaction();

  pinMode(TOUCH_RST, OUTPUT);
  digitalWrite(TOUCH_RST, LOW); delay(10); digitalWrite(TOUCH_RST, HIGH); delay(100);
  Wire.begin(TOUCH_SDA, TOUCH_SCL);
  Wire.beginTransmission(0x63);
  touchAddr = (Wire.endTransmission() == 0) ? 0x63 : 0x3B;
}

void ritaSkarm(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map) {
  uint32_t pixels = lv_area_get_width(area) * lv_area_get_height(area);
  lv_draw_sw_rgb565_swap(px_map, pixels);
  uint8_t x[] = {(uint8_t)(area->x1 >> 8), (uint8_t)area->x1, (uint8_t)(area->x2 >> 8), (uint8_t)area->x2};
  uint8_t y[] = {(uint8_t)((area->y1 + 34) >> 8), (uint8_t)(area->y1 + 34), (uint8_t)((area->y2 + 34) >> 8), (uint8_t)(area->y2 + 34)};
  SPI.beginTransaction(SPISettings(20000000, MSBFIRST, SPI_MODE0));
  lcdCmd(0x2A, x, 4);
  lcdCmd(0x2B, y, 4);
  lcdCmd(0x2C, px_map, pixels * 2);
  SPI.endTransaction();
  lv_display_flush_ready(disp);
}

void lasTouch(lv_indev_t *indev, lv_indev_data_t *data) {
  Wire.beginTransmission(touchAddr);
  Wire.write(0x01);
  if (Wire.endTransmission(true) == 0 && Wire.requestFrom(touchAddr, (uint8_t)6) == 6) {
    Wire.read();
    if (Wire.read() > 0) {
      uint8_t xh = Wire.read();
      uint8_t xl = Wire.read();
      uint8_t yh = Wire.read();
      uint8_t yl = Wire.read();

      data->point.x = ((yh & 0x0F) << 8) | yl;
      data->point.y = ((xh & 0x0F) << 8) | xl;
      data->state = LV_INDEV_STATE_PRESSED;
      return;
    }
  }
  data->state = LV_INDEV_STATE_RELEASED;
}

// =========================================================================
// 2. BLUETOOTH LOW ENERGY (Tvåvägs: skickar hopp + tar emot kommandon)
// =========================================================================
#define SERVICE_UUID        "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_RX   "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_TX   "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

BLEServer *pServer = nullptr;
BLECharacteristic *pTxCharacteristic = nullptr;
bool bleStartad = false;
bool bleAnsluten = false;
bool forraBleAnsluten = false;

// Buffert för inkommande kommandon från datorn (hanteras säkert i loop())
char inkommandeKommando[32] = "";
volatile bool nyttKommando = false;

class BleServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer* server) override {
    bleAnsluten = true;
  }
  void onDisconnect(BLEServer* server) override {
    bleAnsluten = false;
    BLEDevice::startAdvertising();
  }
};

class BleRxCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pCharacteristic) override {
    uint8_t* data = pCharacteristic->getData();
    size_t len = pCharacteristic->getLength();
    if (len > 0 && len < sizeof(inkommandeKommando)) {
      memcpy(inkommandeKommando, data, len);
      inkommandeKommando[len] = '\0';
      nyttKommando = true;
    }
  }
};

void startaBluetooth() {
  if (bleStartad) return;
  BLEDevice::init("JumpMeter-C6");
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new BleServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  // TX: Skickar hoppdata och status till datorn
  pTxCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_TX,
    BLECharacteristic::PROPERTY_NOTIFY
  );
  pTxCharacteristic->addDescriptor(new BLE2902());

  // RX: Tar emot styrkommandon från datorn
  BLECharacteristic *pRxCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_RX,
    BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR
  );
  pRxCharacteristic->setCallbacks(new BleRxCallbacks());

  pService->start();
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  BLEDevice::startAdvertising();
  bleStartad = true;
}

void skickaBluetoothData(const char* meddelande) {
  if (bleStartad && bleAnsluten && pTxCharacteristic != nullptr) {
    char rad[64];
    snprintf(rad, sizeof(rad), "%s\n", meddelande);
    pTxCharacteristic->setValue((uint8_t*)rad, strlen(rad));
    pTxCharacteristic->notify();
  }
}

// =========================================================================
// 3. HOPPMÄTAREN
// =========================================================================

enum HoppLage { LAGE_NORMAL, LAGE_DEPTH };
enum Tillstand {
  MENY,
  BLUETOOTH_VY,
  NORMAL_VANTA_MATTA,
  NORMAL_REDO,
  NORMAL_I_LUFTEN,
  DEPTH_VANTA_TOM,
  DEPTH_VANTA_NEDSLAG,
  DEPTH_I_KONTAKT,
  DEPTH_I_LUFTEN,
  DEPTH_RESET_VANTA_LANDNING,
  DEPTH_RESET_KONTAKT,
  DEPTH_RESET_VANTA_LADA,
  RESULTAT
};

HoppLage valtLage = LAGE_NORMAL;
Tillstand tillstand = MENY;
const char* valtHoppNamn = "Normal Jump";

unsigned long startTid = 0;
unsigned long kontaktStart = 0;
unsigned long kontaktTidMs = 0;
unsigned long slappSedan = 0;
unsigned long tomSedan = 0;
bool harGattAvMatta = false;
const unsigned long MAX_LUFTTID_MS = 1105;

void startaValtLage(HoppLage lage);
void visaMeny();
void visaBluetoothVy();

void valjNormalCb(lv_event_t *e)    { startaValtLage(LAGE_NORMAL); }
void valjDepthCb(lv_event_t *e)     { startaValtLage(LAGE_DEPTH); }
void valjBluetoothCb(lv_event_t *e) {
  startaBluetooth();
  forraBleAnsluten = bleAnsluten;
  visaBluetoothVy();
  tillstand = BLUETOOTH_VY;
}

void tillMenyCb(lv_event_t *e) {
  visaMeny();
  tillstand = MENY;
  skickaBluetoothData("STATE:MENU");
}

lv_obj_t* nySkarm(uint32_t bakgrund) {
  lv_obj_t *scr = lv_screen_active();
  lv_obj_clean(scr);
  lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_event_cb(scr, tillMenyCb);
  lv_obj_set_style_bg_color(scr, lv_color_hex(bakgrund), 0);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  return scr;
}

void visaMeny() {
  lv_obj_t *scr = nySkarm(0x101418);

  if (bleAnsluten) {
    lv_obj_t *status = lv_label_create(scr);
    lv_label_set_text(status, "PC CONNECTED");
    lv_obj_set_style_text_font(status, LV_FONT_DEFAULT, 0);
    lv_obj_set_style_text_color(status, lv_color_hex(0x00E676), 0);
    lv_obj_align(status, LV_ALIGN_TOP_MID, 0, 7);

    lv_obj_t *kort = lv_obj_create(scr);
    lv_obj_set_size(kort, 296, 112);
    lv_obj_align(kort, LV_ALIGN_CENTER, 0, 20);
    lv_obj_set_style_bg_color(kort, lv_color_hex(0x181E26), 0);
    lv_obj_set_style_bg_opa(kort, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(kort, lv_color_hex(0x2A3340), 0);
    lv_obj_set_style_border_width(kort, 1, 0);
    lv_obj_set_style_radius(kort, 14, 0);

    lv_obj_t *etikett = lv_label_create(kort);
    lv_label_set_text(etikett, "NEXT JUMP");
    lv_obj_set_style_text_font(etikett, LV_FONT_DEFAULT, 0);
    lv_obj_set_style_text_color(etikett, lv_color_hex(0x8B98A8), 0);
    lv_obj_align(etikett, LV_ALIGN_TOP_MID, 0, 8);

    lv_obj_t *hopptyp = lv_label_create(kort);
    lv_label_set_text(hopptyp, valtHoppNamn);
    lv_label_set_long_mode(hopptyp, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(hopptyp, 276);
    lv_obj_set_style_text_font(hopptyp, strlen(valtHoppNamn) <= 13 ? STOR_FONT : MELLAN_FONT, 0);
    lv_obj_set_style_text_align(hopptyp, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(hopptyp, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(hopptyp, LV_ALIGN_CENTER, 0, 14);

    lv_refr_now(NULL);
    return;
  }

  lv_obj_t *btnNormal = lv_button_create(scr);
  lv_obj_set_size(btnNormal, 148, 92);
  lv_obj_align(btnNormal, LV_ALIGN_TOP_LEFT, 8, 8);
  lv_obj_set_style_bg_color(btnNormal, lv_color_hex(0x1B5E20), 0);
  lv_obj_add_event_cb(btnNormal, valjNormalCb, LV_EVENT_CLICKED, NULL);

  lv_obj_t *lbl1 = lv_label_create(btnNormal);
  lv_label_set_text(lbl1, "NORMAL\nJUMP");
  lv_obj_set_style_text_font(lbl1, MELLAN_FONT, 0);
  lv_obj_set_style_text_align(lbl1, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(lbl1);

  lv_obj_t *btnDepth = lv_button_create(scr);
  lv_obj_set_size(btnDepth, 148, 92);
  lv_obj_align(btnDepth, LV_ALIGN_TOP_RIGHT, -8, 8);
  lv_obj_set_style_bg_color(btnDepth, lv_color_hex(0x0D47A1), 0);
  lv_obj_add_event_cb(btnDepth, valjDepthCb, LV_EVENT_CLICKED, NULL);

  lv_obj_t *lbl2 = lv_label_create(btnDepth);
  lv_label_set_text(lbl2, "DEPTH\nJUMP");
  lv_obj_set_style_text_font(lbl2, MELLAN_FONT, 0);
  lv_obj_set_style_text_align(lbl2, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(lbl2);

  lv_obj_t *btnBt = lv_button_create(scr);
  lv_obj_set_size(btnBt, 304, 56);
  lv_obj_align(btnBt, LV_ALIGN_BOTTOM_MID, 0, -8);

  uint32_t btFarg = bleAnsluten ? 0x00695C : (bleStartad ? 0x1565C0 : 0x37474F);
  const char* btText = bleAnsluten ? "PC CONNECTED" : (bleStartad ? "BT: WAITING..." : "BLUETOOTH");

  lv_obj_set_style_bg_color(btnBt, lv_color_hex(btFarg), 0);
  lv_obj_add_event_cb(btnBt, valjBluetoothCb, LV_EVENT_CLICKED, NULL);

  lv_obj_t *lbl3 = lv_label_create(btnBt);
  lv_label_set_text(lbl3, btText);
  lv_obj_set_style_text_font(lbl3, MELLAN_FONT, 0);
  lv_obj_center(lbl3);

  lv_refr_now(NULL);
}

void visaBluetoothVy() {
  lv_obj_t *scr = nySkarm(bleAnsluten ? 0x1B5E20 : 0x0D47A1);

  lv_obj_t *rubrik = lv_label_create(scr);
  lv_label_set_text(rubrik, bleAnsluten ? "PC CONNECTED" : "BLUETOOTH");
  lv_obj_set_style_text_font(rubrik, STOR_FONT, 0);
  lv_obj_set_style_text_color(rubrik, lv_color_hex(0xFFFFFF), 0);
  lv_obj_align(rubrik, LV_ALIGN_CENTER, 0, -26);

  lv_obj_t *info = lv_label_create(scr);
  lv_label_set_text(info, bleAnsluten ? "PC CONTROL ONLY" : "Pair: JumpMeter-C6");
  lv_obj_set_style_text_font(info, MELLAN_FONT, 0);
  lv_obj_set_style_text_color(info, lv_color_hex(0xE0E0E0), 0);
  lv_obj_align(info, LV_ALIGN_CENTER, 0, 20);

  lv_obj_t *tips = lv_label_create(scr);
  lv_label_set_text(tips, "Tap screen for menu");
  lv_obj_set_style_text_color(tips, lv_color_hex(0xBDBDBD), 0);
  lv_obj_align(tips, LV_ALIGN_BOTTOM_MID, 0, -6);

  if (!bleAnsluten) {
    lv_obj_add_event_cb(scr, tillMenyCb, LV_EVENT_CLICKED, NULL);
  }
  lv_refr_now(NULL);
}

void visaStatus(uint32_t bakgrund, const char* storText, const char* litenText) {
  lv_obj_t *scr = nySkarm(bakgrund);

  if (bleAnsluten) {
    lv_obj_t *hopptyp = lv_label_create(scr);
    lv_label_set_text(hopptyp, valtHoppNamn);
    lv_label_set_long_mode(hopptyp, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(hopptyp, 260);
    lv_obj_set_style_text_font(hopptyp, LV_FONT_DEFAULT, 0);
    lv_obj_set_style_text_align(hopptyp, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(hopptyp, lv_color_hex(0xDCE6F0), 0);
    lv_obj_align(hopptyp, LV_ALIGN_TOP_MID, 0, 6);
  }

  lv_obj_t *rubrik = lv_label_create(scr);
  lv_label_set_text(rubrik, storText);
  lv_obj_set_style_text_font(rubrik, STOR_FONT, 0);
  lv_obj_set_style_text_color(rubrik, lv_color_hex(0xFFFFFF), 0);
  lv_obj_align(rubrik, LV_ALIGN_CENTER, 0, -22);

  lv_obj_t *info = lv_label_create(scr);
  lv_label_set_text(info, litenText);
  lv_obj_set_style_text_font(info, MELLAN_FONT, 0);
  lv_obj_set_style_text_color(info, lv_color_hex(0xE0E0E0), 0);
  lv_obj_align(info, LV_ALIGN_CENTER, 0, 28);

  if (bleAnsluten) {
    lv_obj_t *pcBadge = lv_label_create(scr);
    lv_label_set_text(pcBadge, "PC");
    lv_obj_set_style_text_color(pcBadge, lv_color_hex(0x00E676), 0);
    lv_obj_align(pcBadge, LV_ALIGN_TOP_RIGHT, -8, 4);
  }

  lv_refr_now(NULL);
}

void visaResultat(float hojdCm, const char* detaljText) {
  lv_obj_t *scr = nySkarm(0x101418);

  if (bleAnsluten) {
    lv_obj_t *hopptyp = lv_label_create(scr);
    lv_label_set_text(hopptyp, valtHoppNamn);
    lv_label_set_long_mode(hopptyp, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(hopptyp, 260);
    lv_obj_set_style_text_font(hopptyp, LV_FONT_DEFAULT, 0);
    lv_obj_set_style_text_align(hopptyp, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_color(hopptyp, lv_color_hex(0xDCE6F0), 0);
    lv_obj_align(hopptyp, LV_ALIGN_TOP_MID, 0, 6);
  }

  char hojdText[16];
  snprintf(hojdText, sizeof(hojdText), "%.1f cm", hojdCm);

  lv_obj_t *rubrik = lv_label_create(scr);
  lv_label_set_text(rubrik, hojdText);
  lv_obj_set_style_text_font(rubrik, STOR_FONT, 0);
  lv_obj_set_style_text_color(rubrik, lv_color_hex(0x00E676), 0);
  lv_obj_align(rubrik, LV_ALIGN_CENTER, 0, -32);

  lv_obj_update_layout(rubrik);
  lv_obj_set_style_transform_pivot_x(rubrik, lv_obj_get_width(rubrik) / 2, 0);
  lv_obj_set_style_transform_pivot_y(rubrik, lv_obj_get_height(rubrik) / 2, 0);
  lv_obj_set_style_transform_scale(rubrik, RESULTAT_SKALA, 0);

  lv_obj_t *info = lv_label_create(scr);
  lv_label_set_text(info, detaljText);
  lv_obj_set_style_text_font(info, MELLAN_FONT, 0);
  lv_obj_set_style_text_color(info, lv_color_hex(0xFFFFFF), 0);
  lv_obj_align(info, LV_ALIGN_CENTER, 0, 26);

  lv_obj_t *tips = lv_label_create(scr);
  lv_label_set_text(tips, bleAnsluten ? "Sent to PC" : "Tap screen for menu");
  lv_obj_set_style_text_color(tips, lv_color_hex(0x757575), 0);
  lv_obj_align(tips, LV_ALIGN_BOTTOM_MID, 0, -6);

  if (!bleAnsluten) {
    lv_obj_add_event_cb(scr, tillMenyCb, LV_EVENT_CLICKED, NULL);
  }
  lv_refr_now(NULL);
}

void startaValtLage(HoppLage lage) {
  valtLage = lage;
  slappSedan = 0;

  if (lage == LAGE_NORMAL) {
    visaStatus(0xE65100, "STEP ON", "Stand on mat");
    tillstand = NORMAL_VANTA_MATTA;
    skickaBluetoothData("STATE:STEP_ON");
  } else {
    if (digitalRead(MAT_PIN) == LOW) {
      visaStatus(0xB71C1C, "CLEAR MAT", "Step onto box");
      skickaBluetoothData("STATE:CLEAR_MAT");
    } else {
      visaStatus(0x1B5E20, "DROP & JUMP", "Step off box");
      skickaBluetoothData("STATE:DROP_READY");
    }
    tillstand = DEPTH_VANTA_TOM;
  }
}

void avbrytForLangtHopp() {
  harGattAvMatta = false;
  tomSedan = 0;
  slappSedan = 0;

  if (valtLage == LAGE_NORMAL) {
    visaStatus(0xB71C1C, "JUMP TOO HIGH", "Step on mat to reset");
    tillstand = NORMAL_VANTA_MATTA;
  } else {
    visaStatus(0xB71C1C, "JUMP TOO HIGH", "Land, then step back onto box");
    tillstand = DEPTH_RESET_VANTA_LANDNING;
  }
  skickaBluetoothData("STATE:TOO_HIGH");
}

void setValtHoppFranKod(char kod) {
  switch (kod) {
    case 'N': valtHoppNamn = "Normal Jump"; break;
    case 'L': valtHoppNamn = "Single Leg Jump (left)"; break;
    case 'R': valtHoppNamn = "Single Leg Jump (right)"; break;
    case 'D': valtHoppNamn = "Depth Jump"; break;
    case 'X': valtHoppNamn = "Single Leg Depth Jump (left)"; break;
    case 'Y': valtHoppNamn = "Single Leg Depth Jump (right)"; break;
    case 'C': valtHoppNamn = "Counter movement jump"; break;
    case 'S': valtHoppNamn = "Squat jump"; break;
    default: break;
  }
}

// Kör kommandon som skickats från datorn
void hanteraBleKommando(const char* cmd) {
  if (strncmp(cmd, "CMD:NORMAL:", 11) == 0) {
    setValtHoppFranKod(cmd[11]);
    startaValtLage(LAGE_NORMAL);
  } else if (strncmp(cmd, "CMD:DEPTH:", 10) == 0) {
    setValtHoppFranKod(cmd[10]);
    startaValtLage(LAGE_DEPTH);
  } else if (strncmp(cmd, "CMD:NORMAL", 10) == 0) {
    valtHoppNamn = "Normal Jump";
    startaValtLage(LAGE_NORMAL);
  } else if (strncmp(cmd, "CMD:DEPTH", 9) == 0) {
    valtHoppNamn = "Depth Jump";
    startaValtLage(LAGE_DEPTH);
  } else if (strncmp(cmd, "CMD:MENU", 8) == 0) {
    visaMeny();
    tillstand = MENY;
    skickaBluetoothData("STATE:MENU");
  }
}

void setup() {
  pinMode(MAT_PIN, INPUT_PULLUP);
  startaSkarmOchTouch();

  lv_init();
  lv_tick_set_cb((lv_tick_get_cb_t)millis);

  lv_display_t *disp = lv_display_create(320, 172);
  lv_display_set_flush_cb(disp, ritaSkarm);
  lv_display_set_buffers(disp, draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);

  lv_indev_t *touch = lv_indev_create();
  lv_indev_set_type(touch, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(touch, lasTouch);

  startaBluetooth();
  visaMeny();
}

void loop() {
  // 1. Kolla om datorn skickat ett kommando via Bluetooth
  if (nyttKommando) {
    char lokalCmd[32];
    noInterrupts();
    strncpy(lokalCmd, inkommandeKommando, sizeof(lokalCmd));
    lokalCmd[sizeof(lokalCmd) - 1] = '\0';
    nyttKommando = false;
    interrupts();

    hanteraBleKommando(lokalCmd);
  }

  // 2. Uppdatera skärmen direkt om datorn ansluter eller kopplar ner
  if (bleAnsluten != forraBleAnsluten) {
    forraBleAnsluten = bleAnsluten;
    if (tillstand == BLUETOOTH_VY || tillstand == MENY) {
      visaMeny();
      tillstand = MENY;
    }
    if (bleAnsluten) {
      skickaBluetoothData("STATE:MENU");
    }
  }

  // 3. Hopplogik
  switch (tillstand) {

    case MENY:
    case BLUETOOTH_VY:
      lv_timer_handler();
      delay(5);
      break;

    // --- FLÖDE 1: NORMAL JUMP ---
    case NORMAL_VANTA_MATTA:
      if (digitalRead(MAT_PIN) == LOW) {
        delay(350);
        visaStatus(0x1B5E20, "JUMP!", "Jump when ready");
        skickaBluetoothData("STATE:READY");
        slappSedan = 0;
        tillstand = NORMAL_REDO;
      }
      break;

    case NORMAL_REDO:
      if (digitalRead(MAT_PIN) == HIGH) {
        if (slappSedan == 0) slappSedan = millis();
        if (millis() - slappSedan >= 30) {
          startTid = slappSedan;
          visaStatus(0x0D47A1, "IN THE AIR", "");
          skickaBluetoothData("STATE:IN_AIR");
          tillstand = NORMAL_I_LUFTEN;
        }
      } else {
        slappSedan = 0;
      }
      break;

    case NORMAL_I_LUFTEN:
      if (millis() - startTid >= MAX_LUFTTID_MS) {
        avbrytForLangtHopp();
      } else if (digitalRead(MAT_PIN) == LOW && (millis() - startTid) > 150) {
        float luftTid = (millis() - startTid) / 1000.0;
        float hojdCm  = ((9.81 * luftTid * luftTid) / 8.0) * 100.0;

        char detaljText[28], btData[48];
        snprintf(detaljText, sizeof(detaljText), "Flight: %.3f s", luftTid);
        snprintf(btData, sizeof(btData), "NORMAL,%.1f cm,%.3f s", hojdCm, luftTid);

        skickaBluetoothData(btData);
        visaResultat(hojdCm, detaljText);

        harGattAvMatta = false;
        tomSedan = 0;
        tillstand = RESULTAT;
      }
      break;

    // --- FLÖDE 2: DEPTH JUMP ---
    case DEPTH_VANTA_TOM:
      if (digitalRead(MAT_PIN) == HIGH) {
        visaStatus(0x1B5E20, "DROP & JUMP", "Step off box");
        skickaBluetoothData("STATE:DROP_READY");
        tillstand = DEPTH_VANTA_NEDSLAG;
      }
      break;

    case DEPTH_VANTA_NEDSLAG:
      if (digitalRead(MAT_PIN) == LOW) {
        kontaktStart = millis();
        tillstand = DEPTH_I_KONTAKT;
      }
      break;

    case DEPTH_I_KONTAKT:
      if (digitalRead(MAT_PIN) == HIGH && (millis() - kontaktStart) > 60) {
        unsigned long nu = millis();
        kontaktTidMs = nu - kontaktStart;
        startTid = nu;

        visaStatus(0x0D47A1, "IN THE AIR", "");
        skickaBluetoothData("STATE:IN_AIR");
        tillstand = DEPTH_I_LUFTEN;
      }
      break;

    case DEPTH_I_LUFTEN:
      if (millis() - startTid >= MAX_LUFTTID_MS) {
        avbrytForLangtHopp();
      } else if (digitalRead(MAT_PIN) == LOW && (millis() - startTid) > 150) {
        float luftTid = (millis() - startTid) / 1000.0;
        float hojdMeter = (9.81 * luftTid * luftTid) / 8.0;
        float hojdCm = hojdMeter * 100.0;
        float rsi = hojdMeter / (kontaktTidMs / 1000.0);

        char detaljText[32], btData[64];
        snprintf(detaljText, sizeof(detaljText), "%lu ms | RSI %.2f", kontaktTidMs, rsi);
        snprintf(btData, sizeof(btData), "DEPTH,%.1f cm,%lu ms,RSI %.2f,%.3f s", hojdCm, kontaktTidMs, rsi, luftTid);

        skickaBluetoothData(btData);
        visaResultat(hojdCm, detaljText);

        harGattAvMatta = false;
        tomSedan = 0;
        tillstand = RESULTAT;
      }
      break;

    case DEPTH_RESET_VANTA_LANDNING:
      if (digitalRead(MAT_PIN) == LOW) {
        kontaktStart = millis();
        tillstand = DEPTH_RESET_KONTAKT;
      }
      break;

    case DEPTH_RESET_KONTAKT:
      if (digitalRead(MAT_PIN) == HIGH) {
        tillstand = DEPTH_RESET_VANTA_LANDNING;
      } else if (millis() - kontaktStart >= 60) {
        visaStatus(0xB71C1C, "RESET", "Step back onto box");
        tillstand = DEPTH_RESET_VANTA_LADA;
      }
      break;

    case DEPTH_RESET_VANTA_LADA:
      if (digitalRead(MAT_PIN) == HIGH) {
        visaStatus(0x1B5E20, "DROP & JUMP", "Step off box");
        skickaBluetoothData("STATE:DROP_READY");
        tillstand = DEPTH_VANTA_NEDSLAG;
      }
      break;

    // --- RESULTATSKÄRM ---
    case RESULTAT:
      lv_timer_handler();

      if (!harGattAvMatta) {
        if (digitalRead(MAT_PIN) == HIGH) {
          if (tomSedan == 0) tomSedan = millis();
          if (millis() - tomSedan >= 200) harGattAvMatta = true;
        } else {
          tomSedan = 0;
        }
      } else {
        if (valtLage == LAGE_NORMAL && digitalRead(MAT_PIN) == LOW) {
          startaValtLage(LAGE_NORMAL);
        } else if (valtLage == LAGE_DEPTH && (millis() - tomSedan) >= 2000) {
          startaValtLage(LAGE_DEPTH);
        }
      }

      delay(5);
      break;
  }
}