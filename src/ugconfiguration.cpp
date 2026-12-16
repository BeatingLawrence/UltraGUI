#include "ugconfiguration.h"

using namespace gui;

UGConfiguration& UGConfiguration::instance()
{
    static UGConfiguration configuration;
    return configuration;
}
