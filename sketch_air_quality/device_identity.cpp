#include "device_identity.h"
#include "config.h"

String deviceIdentifier() {
  return String(DEVICE_NAME) + "_" + DEVICE_ID;
}

String mqttBaseTopic() {
  return String(DEVICE_NAME) + "/" + DEVICE_ID;
}
