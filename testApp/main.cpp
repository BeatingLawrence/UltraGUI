#include "demohelpers.h"
#include "mainwindow.h"
#include "ugconfiguration.h"

int main(int argc, char *argv[])
{
    demo::Application a(argc, argv);
#ifdef Q_OS_ANDROID
    gui::UGConfiguration::instance().setPointingDevice(gui::PointingDevice::TouchScreen);
#endif
    MainWindow w;
    w.show();
    return a.exec();
}
