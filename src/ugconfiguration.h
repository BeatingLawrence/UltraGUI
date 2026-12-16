#ifndef ULTRAGUI_UGCONFIGURATION_H
#define ULTRAGUI_UGCONFIGURATION_H

#include "ultragui_global.h"

namespace gui
{
    enum class PointingDevice
    {
        Mouse,
        TouchScreen
    };

    // Process-wide shared configuration. Configure it once at startup, before
    // creating widgets; every component reads the relevant settings from here.
    class ULTRAGUI_EXPORT UGConfiguration
    {
       public:
        static UGConfiguration& instance();

        UGConfiguration(const UGConfiguration&) = delete;
        UGConfiguration& operator=(const UGConfiguration&) = delete;

        PointingDevice pointingDevice() const { return m_pointingDevice; }

        void setPointingDevice(PointingDevice device) { m_pointingDevice = device; }

       private:
        UGConfiguration() = default;

        PointingDevice m_pointingDevice = PointingDevice::Mouse;
    };
}  // namespace gui

#endif  // ULTRAGUI_UGCONFIGURATION_H
