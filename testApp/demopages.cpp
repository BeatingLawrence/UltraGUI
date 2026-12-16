#include "mainwindow.h"
#include "demoui.h"
#include "demohelpers.h"
#include "ugbuttonarray.h"
#include "ugconfiguration.h"
#include "ugtoggle.h"
#include "ugled.h"
#include "uglogger.h"
#include "ugselector.h"
#include "ugscroll.h"
#include "ugpicker.h"
#include "ugslider.h"
#include "ugsegdisplay.h"
#include "ugplotter.h"
#include "ugoscilloscope.h"
#include "ugloadingbar.h"
#include "ugloadingcircle.h"
#include "ugloadingdots.h"
#include "ugloadingsquares.h"
#include "ugframe.h"
#include <QDoubleSpinBox>
#include <QSignalBlocker>
#include <QSlider>
#include <QSpinBox>
#include <QStackedWidget>
#include <QStyle>
#include <limits>

using namespace gui;

QWidget* MainWindow::buildButtonsPage()
{
    auto page = demo::page("pageButtons", "Buttons and states", "Test press, toggle, manual control, icons and hover feedback. Events are collected in the log.");
    auto* box = demo::card(page.cards, "UGButton", "A tint of the accent color indicates hover; the solid color indicates the active state.");
    auto* examples = demo::controls(box);
    d->testButton = demo::button("Press me", "testButton");
    d->testButton->setActiveText("Active");
    examples->addWidget(d->testButton);
    d->iconButton = demo::button("", "iconButton");
    d->iconButton->setAccessibleName("Button with icon");
    d->iconButton->setIcon(style()->standardIcon(QStyle::SP_MediaPlay));
    d->iconButton->setIconSize(QSize(24, 24));
    examples->addWidget(d->iconButton);
    auto* disabled = demo::button("Disabled"); disabled->setEnabled(false); examples->addWidget(disabled);
    const bool mouseMode = UGConfiguration::instance().pointingDevice() == PointingDevice::Mouse;
    d->hover = demo::check("Hovering", mouseMode, "hoverEnabled");
    d->hover->setEnabled(mouseMode);
    d->buttonToggle = demo::check("Toggle mode", false, "buttonToggle");
    d->buttonAuto = demo::check("Automatic state", true, "buttonAuto");
    d->buttonSync = demo::check("Color synced to state", true, "buttonSync");
    for (auto* check : {d->hover, d->buttonToggle, d->buttonAuto, d->buttonSync})
    {
        box->addWidget(check);
        connect(check, &QCheckBox::toggled, this, [this] { configureButton(); });
    }
    auto* actions = demo::controls(box);
    auto* forceOn = demo::button("Force ON", "forceButtonOn");
    auto* forceOff = demo::button("Force OFF", "forceButtonOff");
    auto* blink = demo::button("Blink", "blinkButton");
    auto* ledButton = demo::button("LED ON/OFF", "independentButtonLed");
    ledButton->setEnabled(false);
    for (auto* button : {forceOn, forceOff, blink, ledButton}) actions->addWidget(button);
    connect(forceOn, &UGButton::onClick, this, [this] { d->buttonToggle->setChecked(true); d->testButton->setState(true); d->led->activate(); log("State applied: ON"); });
    connect(forceOff, &UGButton::onClick, this, [this] { d->testButton->setState(false); d->led->deactivate(); log("State applied: OFF"); });
    connect(blink, &UGButton::onClick, d->testButton, &UGButton::blink);
    connect(ledButton, &UGButton::onClick, this, [this] { d->testButton->setLedState(!d->testButton->isLedActive()); });
    connect(d->buttonSync, &QCheckBox::toggled, ledButton, [ledButton](bool sync) { ledButton->setEnabled(!sync); });
    auto* fit = demo::check("Fit text", false);
    box->addWidget(fit);
    connect(fit, &QCheckBox::toggled, this, [this](bool on) { d->testButton->setTextFit(on); d->testButton->update(); });
    connect(d->testButton, &UGButton::onClick, this, [this] { log("UGButton: click"); });
    connect(d->testButton, &UGButton::onChange, this, [this](bool on) {
        log(QString(d->buttonAuto->isChecked() ? "State: %1" : "Request: %1").arg(on ? "ON" : "OFF"));
        if (d->buttonAuto->isChecked()) d->led->activate(on);
    });
    connect(d->iconButton, &UGButton::onClick, this, [this] { log("UGButton: icon pressed"); });
    box->addWidget(demo::label("Disable automatic state to separate the request from the actual change. The separate LED shows the applied state."));

    box = demo::card(page.cards, "UGToggle · UGLed", "A switch with ON/OFF labels and an independent status indicator.");
    auto* stateRow = demo::controls(box);
    d->toggle = new UGToggle;
    d->toggle->setObjectName("demoToggle");
    d->toggle->setMinimumSize(140, 44);
    d->toggle->setOnText("ON"); d->toggle->setOffText("OFF"); d->toggle->useHovering(true);
    stateRow->addWidget(d->toggle);
    d->led = new UGLed;
    d->led->setObjectName("statusLed"); d->led->setFixedSize(44, 44);
    stateRow->addWidget(d->led);
    auto* automatic = demo::check("Automatic toggle", true, "toggleAuto");
    box->addWidget(automatic);
    connect(automatic, &QCheckBox::toggled, d->toggle, &UGToggle::setAutoMode);
    connect(d->toggle, &UGToggle::onChange, this, [this, automatic](bool on) {
        log(QString("UGToggle: %1 %2").arg(automatic->isChecked() ? "state" : "request", on ? "ON" : "OFF"));
        if (automatic->isChecked()) d->led->activate(on);
    });
    auto* toggleActions = demo::controls(box);
    auto* toggleOn = demo::button("Turn toggle on"); auto* toggleOff = demo::button("Turn toggle off");
    toggleActions->addWidget(toggleOn); toggleActions->addWidget(toggleOff);
    connect(toggleOn, &UGButton::onClick, this, [this] { d->toggle->setState(true); d->led->activate(); });
    connect(toggleOff, &UGButton::onClick, this, [this] { d->toggle->setState(false); d->led->deactivate(); });
    auto* ledState = demo::check("Turn on LED only", false, "ledState"); box->addWidget(ledState);
    connect(ledState, &QCheckBox::toggled, d->led, &UGLed::activate);
    auto* border = new QSpinBox; border->setRange(0, 8); border->setValue(1); border->setMinimumHeight(40);
    demo::form(box)->addRow("LED border", border);
    connect(border, &QSpinBox::valueChanged, this, [this](int value) { d->led->ledBorderThickness(value); d->led->update(); });

    box = demo::card(page.cards, "UGLogger", "An animated log to observe clicks, requests and state changes. Double-click to add a test event.");
    d->logger = new UGLogger;
    d->logger->setObjectName("eventLogger"); d->logger->setMinimumHeight(100); d->logger->setMaximumHeight(100);
    box->addWidget(d->logger);
    auto* logActions = demo::controls(box);
    auto* entry = demo::button("Generate event", "addLogEvent"); auto* clear = demo::button("Clear", "clearLog");
    logActions->addWidget(entry); logActions->addWidget(clear);
    connect(entry, &UGButton::onClick, this, [this] { log("Test event received"); });
    connect(clear, &UGButton::onClick, d->logger, &UGLogger::clear);
    connect(d->logger, &UGLogger::onDoubleClick, this, [this] { log("UGLogger: double click"); });
    configureButton();
    return page.scroll;
}

QWidget* MainWindow::buildSelectionPage()
{
    auto page = demo::page("pageSelection", "Selections and lists", "Button groups, vertical selections and lists: each choice returns an identifier and can carry application data.");
    auto* box = demo::card(page.cards, "UGButtonArray", "The same group laid out horizontally or vertically. Hide an entry and watch the layout reflow.");
    d->horizontalArray = new UGButtonArray; d->horizontalArray->setObjectName("horizontalArray");
    d->verticalArray = new UGButtonArray; d->verticalArray->setObjectName("verticalArray"); d->verticalArray->setArrayDir(AD_Vertical);
    for (int i = 1; i <= 3; ++i)
    {
        const UltraEntry entry(QStringList{"One", "Two", "Three"}[i - 1], i);
        d->horizontalArray->addButton(entry); d->verticalArray->addButton(entry);
    }
    for (auto* array : {d->horizontalArray, d->verticalArray})
    {
        for (auto* button : array->findChildren<UGButton*>()) { button->setMinimumHeight(44); button->useHovering(true); }
        box->addWidget(array);
        connect(array, &UGButtonArray::onClick, this, [this](const UltraEntry* entry) {
            d->selectionStatus->setText(QString("Button: %1 · ID %2").arg(entry->text).arg(entry->id));
            log("UGButtonArray: " + entry->text);
        });
    }
    auto* hide = demo::check("Hide choice 2", false, "hideArrayEntry"); box->addWidget(hide);
    connect(hide, &QCheckBox::toggled, this, [this](bool on) { d->horizontalArray->setVisible(2, !on); d->verticalArray->setVisible(2, !on); });
    d->selectionStatus = demo::label("Press a choice to read its ID.", "selectionStatus"); box->addWidget(d->selectionStatus);

    box = demo::card(page.cards, "UGSelector", "An animated selection that changes the content of the panel below. Disabled entries cannot be selected.");
    d->selector = new UGSelector; d->selector->setObjectName("demoSelector"); d->selector->setMinimumHeight(144);
    d->selectionPreview = new QStackedWidget; d->selectionPreview->setMinimumHeight(74);
    const QStringList names{"Overview", "Details", "Settings"};
    const QStringList messages{"The selection shows this summary.", "Each entry can be associated with a page or an object.", "The page changes without rebuilding its controls."};
    for (int i = 0; i < names.size(); ++i)
    {
        auto* preview = new QWidget;
        auto* layout = new QVBoxLayout(preview); layout->setContentsMargins(0, 0, 0, 0); layout->addWidget(demo::label(messages[i]));
        d->selectionPreview->addWidget(preview);
        UltraEntry entry(names[i], i + 1); entry.data = preview;
        d->selector->addEntry(entry, i == 0);
    }
    box->addWidget(d->selector); box->addWidget(d->selectionPreview);
    connect(d->selector, &UGSelector::onClickForStacked, d->selectionPreview, &QStackedWidget::setCurrentWidget);
    auto* gray = demo::check("Disable Details", false, "disableSelectorEntry"); box->addWidget(gray);
    connect(gray, &QCheckBox::toggled, this, [this](bool on) { d->selector->setGrayed(2, on); });

    box = demo::card(page.cards, "UGScroll", "Use the arrows to scroll through options, with animated transitions and circular wrap-around.");
    d->scroll = new UGScroll; d->scroll->setObjectName("demoScroll"); d->scroll->setMinimumHeight(44);
    d->scroll->addEntry(UltraEntry("Small", 1));
    d->scroll->addEntry(UltraEntry("Unavailable", 2, true));
    d->scroll->addEntry(UltraEntry("Large", 3));
    d->scroll->hideGrayedEntries(true);
    box->addWidget(d->scroll);
    auto* skip = demo::check("Skip disabled entries", true, "skipGrayed");
    auto* rounded = demo::check("Rounded ends", true);
    const bool touchMode = UGConfiguration::instance().pointingDevice() == PointingDevice::TouchScreen;
    auto* touch = demo::check("Touch mode without hover", touchMode);
    for (auto* check : {skip, rounded, touch}) box->addWidget(check);
    connect(skip, &QCheckBox::toggled, d->scroll, &UGScroll::hideGrayedEntries);
    connect(rounded, &QCheckBox::toggled, d->scroll, &UGScroll::setRounded);
    connect(touch, &QCheckBox::toggled, d->scroll, &UGScroll::setTouchScreenMode);
    auto* scrollStatus = demo::label("Initial choice: Small"); box->addWidget(scrollStatus);
    connect(d->scroll, &UGScroll::onChange, this, [scrollStatus](int id) { scrollStatus->setText(QString("Selected ID: %1").arg(id)); });

    box = demo::card(page.cards, "UGPicker", "A pop-up list with IDs and associated data. Add options even while the list is open.");
    d->picker = new UGPicker; d->picker->setObjectName("demoPicker"); d->picker->setMinimumHeight(44);
    d->picker->setBorder(true); d->picker->setRadius(7); d->picker->setMaxLines(6);
    box->addWidget(d->picker);
    d->pickerStatus = demo::label("", "pickerStatus"); box->addWidget(d->pickerStatus);
    auto* pickerActions = demo::controls(box);
    auto* add = demo::button("Add option", "addPickerEntry"); auto* reset = demo::button("Reset list", "resetPicker");
    pickerActions->addWidget(add); pickerActions->addWidget(reset);
    d->autoAdd = demo::check("Automatic addition (max 100)", false, "autoAddEntries"); box->addWidget(d->autoAdd);
    connect(add, &UGButton::onClick, this, &MainWindow::addPickerEntry);
    connect(reset, &UGButton::onClick, this, &MainWindow::resetPicker);
    connect(d->autoAdd, &QCheckBox::toggled, this, [this] { synchronizeDemoTimers(); });
    connect(d->picker, &UGPicker::onPick, this, [this](const UltraEntry* entry) {
        d->pickerStatus->setText(QString("%1 · ID %2 · %3").arg(entry->text).arg(entry->id).arg(entry->variant.toString()));
    });
    resetPicker();
    return page.scroll;
}

QWidget* MainWindow::buildValuesPage()
{
    auto page = demo::page("pageValues", "Values and displays", "Change a value with the slider or the numeric field. Compare the traditional readout with the seven-segment display.");
    auto* box = demo::card(page.cards, "UGSlider", "Drag the handle, tap the bar or use the wheel. On desktop, middle-click returns the slider to zero.");
    d->slider = new UGSlider; d->slider->setObjectName("demoSlider"); d->slider->setMinimumHeight(44); d->slider->setMaximumHeight(44); d->slider->setRange(-10, 10);
    box->addWidget(d->slider);
    d->valueLabel = demo::label("0.00", "valueReadout"); box->addWidget(d->valueLabel);
    auto* fields = demo::form(box);
    d->value = new QDoubleSpinBox; d->value->setObjectName("numericValue"); d->value->setRange(-10, 10); d->value->setDecimals(2); d->value->setSingleStep(0.25); d->value->setMinimumHeight(40);
    fields->addRow("Value", d->value);
    auto* range = demo::combo({"From −10 to +10", "From 0 to 100", "From −100 to +100"}, "valueRange"); fields->addRow("Range", range);
    auto* zero = demo::button("Reset", "zeroValue"); demo::controls(box)->addWidget(zero);
    connect(d->value, &QDoubleSpinBox::valueChanged, this, &MainWindow::setDemoValue);
    connect(d->slider, &UGSlider::onChange, this, [this](float value) { setDemoValue(value); });
    connect(zero, &UGButton::onClick, this, [this] { setDemoValue(0); });
    connect(range, &QComboBox::currentIndexChanged, this, [this](int index) {
        const int low = index == 0 ? -10 : index == 1 ? 0 : -100;
        const int high = index == 0 ? 10 : 100;
        d->slider->setRange(low, high);
        d->value->setRange(low, high);
        setDemoValue(0);
    });

    box = demo::card(page.cards, "UGSegDisplay", "Integer and decimal digits, units of measure, automatic sign and display of invalid values.");
    d->display = new UGSegDisplay; d->display->setObjectName("segmentDisplay"); d->display->setMinimumHeight(120); d->display->setMaximumHeight(160); d->display->setUnit("V");
    box->addWidget(d->display);
    auto* displayFields = demo::form(box);
    auto* digits = demo::combo({"2 integer · 2 decimals", "3 integer · 1 decimal", "4 integer · 0 decimals"}, "displayDigits");
    auto* unit = demo::combo({"V", "°C", "%", "Hz"}, "displayUnit");
    displayFields->addRow("Digits", digits); displayFields->addRow("Unit", unit);
    connect(digits, &QComboBox::currentIndexChanged, this, [this](int index) { d->display->setDigitsNum(index + 2, 2 - index); d->display->setValue(d->value->value()); });
    connect(unit, &QComboBox::currentTextChanged, this, [this](const QString& text) { d->display->setUnit(text); });
    auto* border = demo::check("Segment border", true); auto* sign = demo::check("Automatic sign", true);
    box->addWidget(border); box->addWidget(sign);
    connect(border, &QCheckBox::toggled, this, [this](bool on) { d->display->drawBorder(on); });
    connect(sign, &QCheckBox::toggled, this, [this](bool on) { d->display->setAutoMinus(on); });
    auto* samples = demo::controls(box);
    auto* negative = demo::button("−3.25", "negativeValue"); auto* nan = demo::button("NaN", "nanValue"); auto* infinity = demo::button("∞", "infiniteValue"); auto* restore = demo::button("Current value", "restoreValue");
    for (auto* button : {negative, nan, infinity, restore}) samples->addWidget(button);
    connect(negative, &UGButton::onClick, this, [this] { if (d->value->minimum() < 0) setDemoValue(-3.25); else d->display->setValue(-3.25f); });
    connect(nan, &UGButton::onClick, this, [this] { d->display->setValue(std::numeric_limits<float>::quiet_NaN()); });
    connect(infinity, &UGButton::onClick, this, [this] { d->display->setValue(std::numeric_limits<float>::infinity()); });
    connect(restore, &UGButton::onClick, this, [this] { d->display->setValue(d->value->value()); });
    setDemoValue(0);
    return page.scroll;
}

QWidget* MainWindow::buildSignalsPage()
{
    auto page = demo::page("pageSignals", "Graphs and signals", "A generated signal feeds the scrolling history and an oscilloscope frame. Also try the narrow pulses to observe the peaks.");
    d->waveform = demo::combo({"Sine wave", "Square wave", "Narrow pulses", "Composite signal"}, "waveform");
    d->graphRunning = demo::check("Acquisition active", true, "graphRunning");
    auto* selected = demo::check("Highlight graphs", false);
    d->signalStatus = demo::label("", "signalStatus");

    auto* box = demo::card(page.cards, "UGPlotter", "Sample history with independent zoom on each axis and navigation through the past.");
    d->plotter = new UGPlotter; d->plotter->setObjectName("demoPlotter"); d->plotter->setMinimumHeight(220); d->plotter->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    d->plotter->setName("History"); d->plotter->setVerticalScale(1.2f, 0.2f); d->plotter->setHorizontalScale(5, 0.005f, 1); d->plotter->setNotchDuration(1); d->plotter->setScrollStep(uint32_t{100});
    box->addWidget(d->plotter);
    demo::form(box)->addRow("Waveform", d->waveform);
    auto* acquisition = demo::controls(box);
    acquisition->addWidget(d->graphRunning); acquisition->addWidget(selected);
    box->addWidget(d->signalStatus);
    auto* zoom = demo::controls(box);
    for (const auto& action : QList<QPair<QString, void (UGPlotter::*)()>>{{"X +", &UGPlotter::zoomIn_X}, {"X −", &UGPlotter::zoomOut_X}, {"Y +", &UGPlotter::zoomIn_Y}, {"Y −", &UGPlotter::zoomOut_Y}})
    {
        auto* button = demo::button(action.first); zoom->addWidget(button); connect(button, &UGButton::onClick, d->plotter, action.second);
    }
    auto* navigation = demo::controls(box);
    auto* older = demo::button("Back", "plotOlder"); auto* newer = demo::button("Forward", "plotNewer"); auto* present = demo::button("Latest sample", "plotLatest");
    for (auto* button : {older, newer, present}) navigation->addWidget(button);
    connect(older, &UGButton::onClick, this, [this] { d->graphRunning->setChecked(false); d->plotter->scroll_L(); });
    connect(newer, &UGButton::onClick, d->plotter, &UGPlotter::scroll_R);
    connect(present, &UGButton::onClick, d->plotter, &UGPlotter::resetCursor);
    auto* exportPlot = demo::button("Export PNG", "exportPlotter"); demo::controls(box)->addWidget(exportPlot);
    connect(exportPlot, &UGButton::onClick, this, [this] { exportGraph(false); });

    box = demo::card(page.cards, "UGOscilloscope", "A complete frame with movable zero time, vertical scale and adjustable number of visible samples.");
    d->scope = new UGOscilloscope; d->scope->setObjectName("demoScope"); d->scope->setMinimumHeight(220); d->scope->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding); d->scope->setMaxValue(1.2f);
    box->addWidget(d->scope);
    auto* scopeFields = demo::form(box);
    d->scopeWindow = demo::combo({}, "scopeWindow");
    d->scopeWindow->addItem("241 samples", 241); d->scopeWindow->addItem("1201 samples", 1201); d->scopeWindow->addItem("4001 samples", 4001); d->scopeWindow->setCurrentIndex(1);
    scopeFields->addRow("Window", d->scopeWindow);
    auto* amplitude = new QDoubleSpinBox; amplitude->setMinimumHeight(40); amplitude->setRange(0.1, 5); amplitude->setSingleStep(0.1); amplitude->setValue(1.2); scopeFields->addRow("Full scale", amplitude);
    d->scopePosition = new QSlider(Qt::Horizontal); d->scopePosition->setObjectName("scopePosition"); d->scopePosition->setRange(0, 4800); d->scopePosition->setMinimumHeight(40); box->addWidget(demo::label("Zero time position")); box->addWidget(d->scopePosition);
    connect(d->scopePosition, &QSlider::valueChanged, this, [this](int position) { d->graphRunning->setChecked(false); m_scopeCenter = position; d->scope->setZeroIndex(position); });
    connect(d->scopeWindow, &QComboBox::currentIndexChanged, this, [this] { updateScopeWindow(); });
    connect(amplitude, &QDoubleSpinBox::valueChanged, this, [this](double value) { d->scope->setMaxValue(value); });
    auto* exportScope = demo::button("Export PNG", "exportScope"); demo::controls(box)->addWidget(exportScope);
    connect(exportScope, &UGButton::onClick, this, [this] { exportGraph(true); });
    connect(d->graphRunning, &QCheckBox::toggled, this, [this](bool running) { d->plotter->setPaused(!running); synchronizeDemoTimers(); });
    connect(selected, &QCheckBox::toggled, this, [this](bool on) { d->plotter->setSelected(on); d->scope->setSelected(on); });
    connect(d->waveform, &QComboBox::currentIndexChanged, this, [this] { rebuildSignal(); });
    rebuildSignal();
    return page.scroll;
}

QWidget* MainWindow::buildLoadingPage()
{
    auto page = demo::page("pageLoading", "Loading and frames", "A shared progression, three families of indicators in four sizes and a status frame. Animations resume when you return to this page.", 3);
    auto* box = demo::card(page.cards, "UGLoadingBar · Progression", "Set a manual target or let the demo advance. The bar reaches the value with a smooth transition.");
    d->bar = new UGLoadingBar; d->bar->setObjectName("demoLoadingBar"); d->bar->setMinimumHeight(28); d->bar->setMaximumHeight(28); d->bar->setRoundedBar(); box->addWidget(d->bar);
    d->progressLabel = demo::label("", "progressLabel"); box->addWidget(d->progressLabel);
    d->progress = new QSlider(Qt::Horizontal); d->progress->setObjectName("progressControl"); d->progress->setRange(0, 1000); d->progress->setMinimumHeight(40); box->addWidget(d->progress);
    d->autoProgress = demo::check("Automatic progress", true, "autoProgress"); box->addWidget(d->autoProgress);
    auto* round = demo::check("Rounded bar", true); box->addWidget(round);
    auto* background = demo::check("Show background", true); box->addWidget(background);
    connect(round, &QCheckBox::toggled, this, [this](bool on) { d->bar->setRoundedBar(on); d->bar->update(); });
    connect(background, &QCheckBox::toggled, this, [this](bool on) { d->bar->drawBackground(on); d->bar->update(); });
    connect(d->autoProgress, &QCheckBox::toggled, this, [this] { synchronizeDemoTimers(); });
    connect(d->progress, &QSlider::valueChanged, this, [this](int value) { d->autoProgress->setChecked(false); setProgress(value); });
    auto* reset = demo::button("Reset now", "resetProgress"); demo::controls(box)->addWidget(reset);
    connect(reset, &UGButton::onClick, this, [this] { d->autoProgress->setChecked(false); d->bar->setProgressBarToZero(); setProgress(0); });

    box = demo::card(page.cards, "Indicator controls", "Compare sizes 64, 48, 32 and 20. Stop and restart the animations or change speed and direction.");
    d->indicatorsRunning = demo::check("Indicators active", true, "indicatorsRunning"); box->addWidget(d->indicatorsRunning);
    auto* speed = demo::combo({"Slow", "Normal", "Fast", "Very fast"}, "animationSpeed"); speed->setCurrentIndex(1); demo::form(box)->addRow("Speed", speed);
    auto* ccw = demo::check("Counterclockwise circles", false, "circleDirection"); box->addWidget(ccw);
    connect(d->indicatorsRunning, &QCheckBox::toggled, this, [this] { setIndicatorState(); });
    connect(speed, &QComboBox::currentIndexChanged, this, &MainWindow::setIndicatorSpeed);
    connect(ccw, &QCheckBox::toggled, this, [this](bool on) { for (auto* circle : d->circles) circle->setCCW(on); });

    for (int family = 0; family < 3; ++family)
    {
        const QStringList titles{"UGLoadingCircle", "UGLoadingDots", "UGLoadingSquares"};
        const QStringList descriptions{"The arc displays the percentage selected on the bar.", "A sequence of dots with four blinking speeds.", "Two elements travel along the border with acceleration and deceleration."};
        auto* gallery = demo::card(page.cards, titles[family], descriptions[family]);
        auto* samples = demo::controls(gallery);
        for (int size : {64, 48, 32, 20})
        {
            auto* sample = new QWidget;
            auto* layout = new QVBoxLayout(sample); layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(8);
            QWidget* indicator = nullptr;
            if (family == 0) { auto* circle = new UGLoadingCircle; d->circles.append(circle); indicator = circle; }
            else if (family == 1) { auto* dots = new UGLoadingDots; d->dots.append(dots); indicator = dots; }
            else { auto* squares = new UGLoadingSquares; d->squares.append(squares); indicator = squares; }
            indicator->setObjectName(QString("indicator_%1_%2").arg(family).arg(size));
            indicator->setFixedSize(size, size);
            auto* stage = new QWidget;
            stage->setFixedHeight(64);
            auto* stageLayout = new QVBoxLayout(stage);
            stageLayout->setContentsMargins(0, 0, 0, 0);
            stageLayout->addWidget(indicator, 0, Qt::AlignCenter);
            layout->addWidget(stage);
            auto* caption = demo::label(QString::number(size)); caption->setAlignment(Qt::AlignCenter); layout->addWidget(caption);
            samples->addWidget(sample);
        }
    }

    box = demo::card(page.cards, "UGFrame", "A container with alignable title and finite or continuous blinking to signal a status.");
    d->frame = new UGFrame; d->frame->setObjectName("demoFrame"); d->frame->setMinimumHeight(110); d->frame->setTitle("Operation status");
    auto* frameLayout = new QVBoxLayout(d->frame); frameLayout->setContentsMargins(16, 28, 16, 16); frameLayout->addWidget(demo::label("The border draws attention without covering the content."));
    box->addWidget(d->frame);
    auto* frameFields = demo::form(box);
    auto* align = demo::combo({"Left", "Center", "Right"}, "frameAlignment"); align->setCurrentIndex(1); frameFields->addRow("Title", align);
    d->blinkCount = new QSpinBox; d->blinkCount->setRange(1, 20); d->blinkCount->setValue(3); d->blinkCount->setMinimumHeight(40); frameFields->addRow("Blinks", d->blinkCount);
    d->repeatFrame = demo::check("Repeat continuously", false); box->addWidget(d->repeatFrame);
    connect(align, &QComboBox::currentIndexChanged, this, [this](int index) { d->frame->setTitle("Operation status", index == 0 ? Qt::AlignLeft : index == 1 ? Qt::AlignHCenter : Qt::AlignRight); });
    auto* frameActions = demo::controls(box);
    auto* blink = demo::button("Blink", "blinkFrame"); auto* stop = demo::button("Stop", "stopFrame");
    frameActions->addWidget(blink); frameActions->addWidget(stop);
    connect(blink, &UGButton::onClick, this, [this] { if (d->repeatFrame->isChecked()) d->frame->blink(true); else d->frame->blink(static_cast<uint8_t>(d->blinkCount->value())); });
    connect(stop, &UGButton::onClick, d->frame, &UGFrame::stop);
    // Put the animated examples before their configuration controls.
    page.cards->moveItem(2, 0);
    page.cards->moveItem(3, 1);
    page.cards->moveItem(4, 2);
    setProgress(350); setIndicatorSpeed(1); setIndicatorState();
    return page.scroll;
}
