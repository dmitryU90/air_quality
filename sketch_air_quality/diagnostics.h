#pragma once
#include <PubSubClient.h>
const char* resetName();

bool publishDiagnostics(PubSubClient& mqtt, const String& base);
bool publishDiagnosticDiscovery(PubSubClient& mqtt, const String& base, const String& availability);
