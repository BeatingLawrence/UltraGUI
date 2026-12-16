#ifndef ULTRAGUI_DEMOUI_H
#define ULTRAGUI_DEMOUI_H

#include <QVector>
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QSlider;
class QSpinBox;
class QStackedWidget;
namespace gui
{
class UGButton; class UGToggle; class UGLed; class UGLogger;
class UGButtonArray; class UGSelector; class UGScroll; class UGPicker;
class UGSlider; class UGSegDisplay; class UGPlotter; class UGOscilloscope;
class UGLoadingBar; class UGLoadingCircle; class UGLoadingDots;
class UGLoadingSquares; class UGFrame;
}

// Non-owning handles; QWidget parents own all controls.
struct DemoUi
{
    QComboBox *navigation = nullptr, *theme = nullptr;
    QLabel* pageCount = nullptr;
    gui::UGButton* accentButton = nullptr;
    gui::UGButton *testButton = nullptr, *iconButton = nullptr;
    gui::UGToggle* toggle = nullptr;
    gui::UGLed* led = nullptr;
    gui::UGLogger* logger = nullptr;
    QCheckBox *hover = nullptr, *buttonToggle = nullptr, *buttonAuto = nullptr, *buttonSync = nullptr;
    QCheckBox* autoAdd = nullptr;
    gui::UGPicker* picker = nullptr;
    QLabel *pickerStatus = nullptr, *selectionStatus = nullptr;
    gui::UGSelector* selector = nullptr;
    QStackedWidget* selectionPreview = nullptr;
    gui::UGScroll* scroll = nullptr;
    gui::UGButtonArray *horizontalArray = nullptr, *verticalArray = nullptr;
    gui::UGSlider* slider = nullptr;
    gui::UGSegDisplay* display = nullptr;
    QDoubleSpinBox* value = nullptr;
    QLabel* valueLabel = nullptr;
    QComboBox *waveform = nullptr, *scopeWindow = nullptr;
    QCheckBox* graphRunning = nullptr;
    QSlider* scopePosition = nullptr;
    QLabel* signalStatus = nullptr;
    gui::UGPlotter* plotter = nullptr;
    gui::UGOscilloscope* scope = nullptr;
    gui::UGLoadingBar* bar = nullptr;
    QSlider* progress = nullptr;
    QCheckBox *autoProgress = nullptr, *indicatorsRunning = nullptr;
    QLabel* progressLabel = nullptr;
    QVector<gui::UGLoadingCircle*> circles;
    QVector<gui::UGLoadingDots*> dots;
    QVector<gui::UGLoadingSquares*> squares;
    gui::UGFrame* frame = nullptr;
    QSpinBox* blinkCount = nullptr;
    QCheckBox* repeatFrame = nullptr;
};
#endif
