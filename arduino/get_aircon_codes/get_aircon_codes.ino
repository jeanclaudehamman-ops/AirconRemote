/*
  GET AIRCON CODES - reads your aircon remote with an IR receiver
  ----------------------------------------------------------------
  Wiring (IR receiver module, e.g. VS1838B / KY-022):
    OUT (or S)  -> Pin 9  (same as your IR robot sketch)
    VCC (or +)  -> 5V
    GND (or -)  -> GND

  How to use:
    1. Upload this sketch.
    2. Open Tools > Serial Monitor and set it to 115200 baud.
    3. Point your aircon remote at the receiver.
    4. Press ON on the remote, then OFF.
    5. Copy the Address and Command numbers it prints into the box
       "PUT YOUR AIRCON REMOTE CODES IN HERE" in aircon_r4.ino.
*/

#define RAW_BUFFER_LENGTH 750   // aircon remotes send long signals
#include <IRremote.hpp>

const uint8_t IR_RECEIVE_PIN = 9;   // <-- the pin your receiver's OUT is on

void setup() {
  Serial.begin(115200);
  delay(1500);
  IrReceiver.begin(IR_RECEIVE_PIN, ENABLE_LED_FEEDBACK);
  Serial.println();
  Serial.println("Ready. Point your aircon remote at the receiver and press ON, then OFF.");
  Serial.println();
}

void loop() {
  if (!IrReceiver.decode()) return;

  if (IrReceiver.decodedIRData.flags & IRDATA_FLAGS_WAS_OVERFLOW) {
    Serial.println("Signal too long to read. Try pressing the button again, closer to the receiver.");
  } else {
    Serial.println("=========================================");
    IrReceiver.printIRResultShort(&Serial);

    if (IrReceiver.decodedIRData.protocol == UNKNOWN) {
      Serial.println("Protocol is UNKNOWN: use OPTION B (raw codes) in aircon_r4.ino.");
      Serial.println("Copy the numbers between { and } below:");
      IrReceiver.compensateAndPrintIRResultAsCArray(&Serial, true);
    } else {
      Serial.print("Protocol: ");
      Serial.println(IrReceiver.getProtocolString());
      Serial.print("Address = 0x");
      Serial.println(IrReceiver.decodedIRData.address, HEX);
      Serial.print("Command = 0x");
      Serial.println(IrReceiver.decodedIRData.command, HEX);
      Serial.println("^ Copy these two numbers into aircon_r4.ino (ON button -> ON_..., OFF button -> OFF_...)");
    }
    Serial.println("=========================================");
    Serial.println();
  }
  IrReceiver.resume();
}
