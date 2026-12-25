#pragma once
#include <PubSubClient.h>

bool publishDiagnostics(PubSubClient& mqtt, const String& base);
bool publishDiagnosticDiscovery(PubSubClient& mqtt, const String& base, const String& availability);
