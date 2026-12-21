#pragma once

#include <PubSubClient.h>

void publishAllDiscovery(PubSubClient& mqtt, const String& baseTopic, const String& availTopic);
