#include "mainwindow.h"
#include "demoui.h"
#include "demohelpers.h"
#include "ui_mainwindow.h"

#include "ultragui.h"
#include "ugbutton.h"
#include "ugtoggle.h"
#include "uglogger.h"
#include "ugled.h"
#include "ugpicker.h"
#include "ugslider.h"
#include "ugsegdisplay.h"
#include "ugplotter.h"
#include "ugoscilloscope.h"
#include "ugloadingbar.h"
#include "ugloadingcircle.h"
#include "ugloadingdots.h"
#include "ugloadingsquares.h"
#include <QApplication>
#include <QColorDialog>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFileDialog>
#include <QImage>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyle>
#include <QtMath>
#include <algorithm>
#include <cmath>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), ui(std::make_unique<Ui::MainWindow>()), d(std::make_unique<DemoUi>()),
      m_pickerTimer(this), m_demoTimer(this)
{
    QApplication::setStyle("Fusion");
    ui->setupUi(this);
    buildHeader();
    ui->stackedWidget->addWidget(buildButtonsPage());
    ui->stackedWidget->addWidget(buildSelectionPage());
    ui->stackedWidget->addWidget(buildValuesPage());
    ui->stackedWidget->addWidget(buildSignalsPage());
    ui->stackedWidget->addWidget(buildLoadingPage());
    ui->stackedWidget->setCurrentIndex(Buttons);
    setDarkTheme(false);
    setAccentColor(QColor("#2563eb"));
    setStyleSheet(
        "QComboBox, QSpinBox, QDoubleSpinBox { padding: 5px; }"
        "QComboBox QAbstractItemView::item { min-height: 36px; }");
    connect(d->navigation, &QComboBox::currentIndexChanged, ui->stackedWidget, &QStackedWidget::setCurrentIndex);
    connect(ui->stackedWidget, &QStackedWidget::currentChanged, this, [this](int index) {
        QSignalBlocker blocker(d->navigation);
        d->navigation->setCurrentIndex(index);
        d->pageCount->setText(QString("%1 / 5").arg(index + 1));
        synchronizeDemoTimers();
    });
    m_pickerTimer.setObjectName("pickerDemoTimer");
    m_pickerTimer.setInterval(1000);
    m_demoTimer.setObjectName("pageDemoTimer");
    m_demoTimer.setInterval(50);
    connect(&m_pickerTimer, &QTimer::timeout, this, &MainWindow::addPickerEntry);
    connect(&m_demoTimer, &QTimer::timeout, this, &MainWindow::demoTick);
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this,
            [this](Qt::ApplicationState) { synchronizeDemoTimers(); });
    m_ready = true;
    synchronizeDemoTimers();
    log("Ready for testing.");
}

MainWindow::~MainWindow() = default;

void MainWindow::buildHeader()
{
    auto* header = new QWidget;
    header->setObjectName("showcaseHeader");
    auto* layout = new QVBoxLayout(header);
    layout->setContentsMargins(16, 12, 16, 12);
    layout->setSpacing(10);
    auto* titleRow = new QHBoxLayout;
    auto* title = demo::label("UltraGUI");
    auto font = title->font(); font.setPointSizeF(21); font.setBold(true); title->setFont(font);
    titleRow->addWidget(title, 1);
    auto* version = demo::label(QString::fromStdString(gui::UltraGui::version().text));
    version->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    titleRow->addWidget(version);
    layout->addLayout(titleRow);
    auto* appearance = demo::controls(layout);
    d->theme = demo::combo({"Light theme", "Dark theme"}, "themeCombo");
    d->theme->setMinimumWidth(112);
    appearance->addWidget(d->theme);
    connect(d->theme, &QComboBox::currentIndexChanged, this, [this](int index) { setDarkTheme(index == 1); });
    for (const auto& color : {QColor("#2563eb"), QColor("#9333ea")})
    {
        auto* swatch = new QPushButton;
        swatch->setAccessibleName("Accent " + color.name());
        swatch->setFixedSize(44, 40);
        swatch->setStyleSheet(QString("background-color: %1; border-radius: 7px;").arg(color.name()));
        appearance->addWidget(swatch);
        connect(swatch, &QPushButton::clicked, this, [this, color] { setAccentColor(color); });
    }
    d->accentButton = demo::button("Other…", "accentColorButton");
    d->accentButton->setAccessibleName("Choose another accent color");
    appearance->addWidget(d->accentButton);
    connect(d->accentButton, &gui::UGButton::onClick, this, [this] {
        const auto color = QColorDialog::getColor(palette().accent().color(), this, "Accent color");
        if (color.isValid()) setAccentColor(color);
    });
    auto* navRow = new QHBoxLayout;
    navRow->setSpacing(8);
    auto* previous = demo::button("‹", "previousPage");
    auto* next = demo::button("›", "nextPage");
    previous->setAccessibleName("Previous section"); next->setAccessibleName("Next section");
    d->navigation = demo::combo({"Buttons and states", "Selections and lists", "Values and displays", "Graphs and signals", "Loading and frames"}, "pageNavigation");
    d->navigation->setAccessibleName("Demo section");
    d->pageCount = demo::label("1 / 5");
    d->pageCount->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    navRow->addWidget(previous); navRow->addWidget(d->navigation, 1); navRow->addWidget(d->pageCount); navRow->addWidget(next);
    layout->addLayout(navRow);
    connect(previous, &gui::UGButton::onClick, this, [this] { d->navigation->setCurrentIndex((d->navigation->currentIndex() + 4) % 5); });
    connect(next, &gui::UGButton::onClick, this, [this] { d->navigation->setCurrentIndex((d->navigation->currentIndex() + 1) % 5); });
    ui->mainLayout->insertWidget(0, header);
}

void MainWindow::setDarkTheme(bool dark)
{
    const bool updates = updatesEnabled();
    setUpdatesEnabled(false);
    const QString sheet = styleSheet();
    setStyleSheet(QString());
    auto p = QApplication::palette();
    p.setColor(QPalette::Window, QColor(dark ? "#111827" : "#edf1f7"));
    p.setColor(QPalette::Base, QColor(dark ? "#334155" : "#e7edf5"));
    p.setColor(QPalette::Button, QColor(dark ? "#283449" : "#e4eaf3"));
    const QColor text(dark ? "#f1f5f9" : "#172033");
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) p.setColor(role, text);
    p.setColor(QPalette::AlternateBase, QColor(dark ? "#94a3b8" : "#64748b"));
    p.setColor(QPalette::Mid, QColor(dark ? "#3b4962" : "#cbd5e1"));
    p.setColor(QPalette::Midlight, p.color(QPalette::Mid));
    p.setColor(QPalette::HighlightedText, Qt::white);
    for (auto role : {QPalette::ButtonText, QPalette::Text, QPalette::WindowText}) p.setColor(QPalette::Disabled, role, QColor(dark ? "#778399" : "#8793a7"));
    QApplication::setPalette(p);
    setPalette(p);
    if (d->iconButton)
    {
        QPixmap icon(48, 48);
        icon.setDevicePixelRatio(2);
        icon.fill(Qt::transparent);
        QPainter painter(&icon);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(Qt::NoPen);
        painter.setBrush(text);
        QPainterPath triangle;
        triangle.moveTo(7, 4); triangle.lineTo(19, 12); triangle.lineTo(7, 20); triangle.closeSubpath();
        painter.drawPath(triangle);
        painter.end();
        d->iconButton->setIcon(QIcon(icon));
    }
    if (auto* header = findChild<QWidget*>("showcaseHeader"))
    {
        QPalette headerPalette;
        headerPalette.setColor(QPalette::Window, QColor(dark ? "#1f2937" : "#ffffff"));
        header->setAutoFillBackground(true);
        header->setPalette(headerPalette);
    }
    setStyleSheet(sheet);
    setUpdatesEnabled(updates);
}

void MainWindow::setAccentColor(const QColor& color)
{
    auto p = palette();
    p.setColor(QPalette::Accent, color);
    p.setColor(QPalette::Highlight, color);
    QApplication::setPalette(p);
    setPalette(p);
}

void MainWindow::log(const QString& message) { if (d->logger) d->logger->push(message); }

void MainWindow::configureButton()
{
    const bool automatic = d->buttonAuto->isChecked();
    if (!automatic && !d->buttonToggle->isChecked())
    {
        QSignalBlocker blocker(d->buttonToggle);
        d->buttonToggle->setChecked(true);
    }
    d->testButton->setToggleMode(d->buttonToggle->isChecked());
    d->testButton->setAutoMode(automatic);
    d->testButton->useHovering(d->hover->isChecked());
    d->testButton->setSync(d->buttonSync->isChecked());
    d->led->deactivate();
}

void MainWindow::setDemoValue(double value)
{
    d->slider->set(static_cast<float>(value));
    d->display->setValue(static_cast<float>(value));
    d->valueLabel->setText(QString::number(value, 'f', 2));
    const QSignalBlocker blocker(d->value);
    d->value->setValue(value);
}

void MainWindow::resetPicker()
{
    d->picker->clear();
    for (int i = 1; i <= 4; ++i) d->picker->addEntry(gui::UltraEntry(QString("Option %1").arg(i), i, false, QString("Data %1").arg(i)));
    m_nextPickerID = 5;
    d->pickerStatus->setText("4 options · no selection");
    synchronizeDemoTimers();
}

void MainWindow::addPickerEntry()
{
    if (m_nextPickerID > 100) return;
    const int id = m_nextPickerID++;
    d->picker->addEntry(gui::UltraEntry(QString("Option %1").arg(id), id, false, QString("Data %1").arg(id)));
    d->pickerStatus->setText(QString("%1 options · open the list and choose").arg(id));
    synchronizeDemoTimers();
}

float MainWindow::sampleAt(int index) const
{
    const double phase = (index % 240) * (2.0 * 3.14159265358979323846 / 240.0);
    switch (d->waveform->currentIndex())
    {
        case 1: return std::sin(phase) >= 0 ? 0.8f : -0.8f;
        case 2: return index % 241 == 0 ? (index % 2 ? -1.0f : 1.0f) : 0.05f * std::sin(phase);
        case 3: return 0.65f * std::sin(phase) + 0.2f * std::sin(phase * 9.0);
        default: return 0.9f * std::sin(phase);
    }
}

void MainWindow::rebuildSignal()
{
    m_scopeFrame.resize(4801);
    for (int i = 0; i < m_scopeFrame.size(); ++i) m_scopeFrame[i] = sampleAt(i);
    m_scopeCenter = 2400;
    d->scope->setFrame(m_scopeFrame, m_scopeCenter);
    { const QSignalBlocker blocker(d->scopePosition); d->scopePosition->setValue(m_scopeCenter); }
    updateScopeWindow();
    d->plotter->setPaused(false);
    d->plotter->clear();
    m_sampleIndex = 0;
    for (int i = 0; i < 1000; ++i) d->plotter->add(sampleAt(m_sampleIndex++));
    d->plotter->setPaused(!d->graphRunning->isChecked());
    d->signalStatus->setText("1000 initial samples · center 2400");
}

void MainWindow::updateScopeWindow()
{
    const auto samples = d->scopeWindow->currentData().toUInt();
    d->scope->setSampleWindow(samples * 0.005f, samples, m_scopeCenter);
}

void MainWindow::setProgress(int value)
{
    m_progress = std::clamp(value, 0, 1000);
    d->bar->setProgressBar(m_progress);
    for (auto* circle : d->circles) circle->setProgress(static_cast<uint8_t>(m_progress / 10));
    const QSignalBlocker blocker(d->progress);
    d->progress->setValue(m_progress);
    d->progressLabel->setText(QString("Target: %1%").arg(m_progress / 10));
}

void MainWindow::setIndicatorState()
{
    const bool running = d->indicatorsRunning->isChecked();
    for (auto* circle : d->circles) circle->setLoading(running);
    for (auto* dots : d->dots) dots->setLoading(running);
    for (auto* squares : d->squares) squares->setLoading(running);
}

void MainWindow::setIndicatorSpeed(int speed)
{
    for (auto* circle : d->circles) circle->setSpeed(120 * (speed + 1));
    for (auto* dots : d->dots) dots->setSpeed(static_cast<gui::UGLoadingDots::BlinkingSpeed>(speed));
    for (auto* squares : d->squares)
    {
        squares->setLoading(false);
        squares->setSpeed(static_cast<gui::UGLoadingSquares::AnimationSpeed>(speed));
        squares->setLoading(d->indicatorsRunning->isChecked());
    }
}

void MainWindow::demoTick()
{
    if (ui->stackedWidget->currentIndex() == Signals)
    {
        for (int i = 0; i < 10; ++i) d->plotter->add(sampleAt(m_sampleIndex++));
        m_scopeCenter = (m_scopeCenter + 2) % m_scopeFrame.size();
        d->scope->setZeroIndex(m_scopeCenter);
        { const QSignalBlocker blocker(d->scopePosition); d->scopePosition->setValue(m_scopeCenter); }
        d->signalStatus->setText(QString("%1 samples generated · center %2").arg(m_sampleIndex).arg(m_scopeCenter));
    }
    else if (ui->stackedWidget->currentIndex() == Loading)
    {
        if (m_progress >= 1000) { d->bar->setProgressBarToZero(); setProgress(0); }
        else setProgress(m_progress + 5);
    }
}

void MainWindow::synchronizeDemoTimers()
{
    if (!m_ready) return;
    const auto state = QGuiApplication::applicationState();
    const bool visible = isVisible() && !isMinimized() && state != Qt::ApplicationHidden && state != Qt::ApplicationSuspended;
    const int page = ui->stackedWidget->currentIndex();
    const bool add = visible && page == Selection && d->autoAdd->isChecked() && m_nextPickerID <= 100;
    const bool animate = visible && ((page == Signals && d->graphRunning->isChecked()) || (page == Loading && d->autoProgress->isChecked()));
    if (add && !m_pickerTimer.isActive()) m_pickerTimer.start();
    else if (!add) m_pickerTimer.stop();
    if (animate && !m_demoTimer.isActive()) m_demoTimer.start();
    else if (!animate) m_demoTimer.stop();
}

bool MainWindow::event(QEvent* event)
{
    const bool result = QMainWindow::event(event);
    if (event->type() == QEvent::Show || event->type() == QEvent::Hide || event->type() == QEvent::WindowStateChange) synchronizeDemoTimers();
    return result;
}

void MainWindow::exportGraph(bool oscilloscope)
{
    const QString file = QFileDialog::getSaveFileName(this, "Export graph", "signal.png", "PNG image (*.png)");
    if (file.isEmpty()) return;
    QWidget* graph = oscilloscope ? static_cast<QWidget*>(d->scope) : static_cast<QWidget*>(d->plotter);
    QImage image(graph->size() * 2, QImage::Format_ARGB32_Premultiplied);
    image.setDevicePixelRatio(2);
    image.fill(Qt::transparent);
    if (oscilloscope) d->scope->renderTo(&image);
    else d->plotter->renderTo(&image);
    if (!image.save(file)) QMessageBox::warning(this, "Export", "Unable to save the graph to the selected path.");
}
