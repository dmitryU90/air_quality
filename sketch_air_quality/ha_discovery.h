#pragma once

#include <PubSubClient.h>

bool publishAllDiscovery(PubSubClient& mqtt, const String& baseTopic, const String& availTopic);
