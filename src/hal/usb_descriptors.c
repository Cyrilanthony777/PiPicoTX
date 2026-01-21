/**
 * Copyright (c) 2023 Raspberry Pi (Trading) Ltd.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "bsp/board_api.h"
#include "rp2350_usb.h"
#include "tusb.h"

//--------------------------------------------------------------------+
// Device Descriptors
//--------------------------------------------------------------------+

// set some example Vendor and Product ID
// the board will use to identify at the host
#define _PID_MAP(itf, n) ((CFG_TUD_##itf) << (n))
#define USB_VID 0x1209 // OpenTX
#define USB_PID 0x4F54 // OpenTX HID
#define USB_BCD 0x0200

// defines a descriptor that will be communicated to the host
tusb_desc_device_t const desc_device = {
    .bLength = sizeof(tusb_desc_device_t),
    .bDescriptorType = TUSB_DESC_DEVICE,
    .bcdUSB = USB_BCD,

    // Use Interface Association Descriptor (IAD) for CDC
    // As required by USB Specs IAD's subclass must be COMMON class (2) and
    // protocol must be IAD (1)
    .bDeviceClass = TUSB_CLASS_MISC,
    .bDeviceSubClass = MISC_SUBCLASS_COMMON,
    .bDeviceProtocol = MISC_PROTOCOL_IAD,

    .bMaxPacketSize0 = CFG_TUD_ENDPOINT0_SIZE,

    .idVendor = USB_VID,
    .idProduct = USB_PID,
    .bcdDevice = 0x0110,

    .iManufacturer = 0x01,
    .iProduct = 0x02,
    .iSerialNumber = 0x03,

    .bNumConfigurations = 0x01};

// called when host requests to get device descriptor
uint8_t const *tud_descriptor_device_cb(void) {
  return (uint8_t const *)&desc_device;
}

//--------------------------------------------------------------------+
// Configuration Descriptor
//--------------------------------------------------------------------+

enum { ITF_NUM_CDC = 0, ITF_NUM_CDC_DATA, ITF_NUM_HID, ITF_NUM_TOTAL };

// Total length of configuration descriptor
#define CONFIG_TOTAL_LEN                                                       \
  (TUD_CONFIG_DESC_LEN + TUD_CDC_DESC_LEN + TUD_HID_DESC_LEN)

// Endpoint numbers
#define EPNUM_CDC_NOTIF 0x81
#define EPNUM_CDC_OUT 0x02
#define EPNUM_CDC_IN 0x82
#define EPNUM_HID 0x84

// NOTE: Removed 'const' so we can patch the HID report descriptor length at
// runtime
uint8_t desc_configuration[] = {
    // Config number, interface count, string index, total length, attribute,
    // power in mA
    TUD_CONFIG_DESCRIPTOR(1, ITF_NUM_TOTAL, 0, CONFIG_TOTAL_LEN, 0x00, 100),

    // Interface 0: CDC Notification
    // Interface 1: CDC Data
    TUD_CDC_DESCRIPTOR(ITF_NUM_CDC, 4, EPNUM_CDC_NOTIF, 8, EPNUM_CDC_OUT,
                       EPNUM_CDC_IN, 64),

    // Interface 2: HID
    // Report descriptor length set to 0 initially, patched in
    // tud_descriptor_configuration_cb
    TUD_HID_DESCRIPTOR(ITF_NUM_HID, 5, HID_ITF_PROTOCOL_NONE, 0, EPNUM_HID,
                       CFG_TUD_HID_EP_BUFSIZE, 5)};

// called when host requests to get configuration descriptor
uint8_t const *tud_descriptor_configuration_cb(uint8_t index) {
  (void)index; // for now, we only have one configuration

  // Patch HID Report Descriptor Length
  // It is located in the HID Descriptor part of the Configuration Descriptor
  // Offset calculation:
  // TUD_CONFIG_DESC_LEN (9)
  // + TUD_CDC_DESC_LEN (66)
  // + TUD_HID_DESC_LEN (25) -> Inside here
  //   HID Interface Desc (9)
  //   HID Descriptor (9) -> wDescriptorLength is at offset 7

  // Pointer to HID Descriptor
  // Start of desc_configuration
  // + 9 (Config)
  // + TUD_CDC_DESC_LEN (CDC)
  // + 9 (HID Interface)
  uint8_t *hid_desc = desc_configuration + 9 + TUD_CDC_DESC_LEN + 9;

  // Get actual report descriptor length
  uint16_t len = 0;
  rp2350_usb_get_hid_descriptor(&len);

  // Patch wDescriptorLength (Little Endian)
  hid_desc[7] = (uint8_t)(len & 0xFF);
  hid_desc[8] = (uint8_t)((len >> 8) & 0xFF);

  return desc_configuration;
}

//--------------------------------------------------------------------+
// HID Report Descriptor
//--------------------------------------------------------------------+

// called when host requests to get HID report descriptor
uint8_t const *tud_hid_descriptor_report_cb(uint8_t instance) {
  (void)instance;
  uint16_t len = 0;
  return rp2350_usb_get_hid_descriptor(&len);
}

//--------------------------------------------------------------------+
// String Descriptors
//--------------------------------------------------------------------+

char const *string_desc_arr[] = {
    (const char[]){0x09, 0x04}, // 0: Supported language is English (0x0409)
    "EdgeTX",                   // 1: Manufacturer
    "EdgeTX Joystick",          // 2: Product
    NULL,                       // 3: Serials (uses unique ID)
    "EdgeTX Serial",            // 4: CDC Interface
    "EdgeTX Joystick",          // 5: HID Interface
};

static uint16_t _desc_str[32];

// called when host requests to get string descriptor
uint16_t const *tud_descriptor_string_cb(uint8_t index, uint16_t langid) {
  (void)langid;
  size_t char_count;

  if (index == 0) {
    memcpy(&_desc_str[1], string_desc_arr[0], 2);
    char_count = 1;
  } else {
    if (index == 3) {
      // Serial (3)
      char_count = board_usb_get_serial(_desc_str + 1, 32);
    } else {
      // Check index validation
      if (index >= sizeof(string_desc_arr) / sizeof(string_desc_arr[0])) {
        return NULL;
      }

      const char *str = string_desc_arr[index];
      char_count = strlen(str);
      if (char_count > 31)
        char_count = 31;

      // Convert ASCII string into UTF-16
      for (size_t i = 0; i < char_count; i++) {
        _desc_str[1 + i] = str[i];
      }
    }
  }

  // First byte is length (including header), second byte is string type
  _desc_str[0] = (uint16_t)((TUSB_DESC_STRING << 8) | (char_count * 2 + 2));

  return _desc_str;
}