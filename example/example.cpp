#include <RCSwitch.h>
RCSwitch tx = RCSwitch();

void setup() {
  tx.enableTransmit(4);      // pin wired to box DATA
  tx.setProtocol(1);         // EV1527 / Princeton timing
  tx.setPulseLength(440);    // T in µs
  tx.setRepeatTransmit(8);   // frames per command
}

void loop() {
  tx.send(5595969, 24);      // CMD3, lock
  delay(5000);
  tx.send(5595970, 24);      // CMD4, unlock
  delay(5000);
}