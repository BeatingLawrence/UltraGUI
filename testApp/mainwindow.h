#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QVector>
#include <memory>

namespace Ui { class MainWindow; }
struct DemoUi;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

protected:
    bool event(QEvent* event) override;

private:
    enum Page { Buttons, Selection, Values, Signals, Loading };
    std::unique_ptr<Ui::MainWindow> ui;
    std::unique_ptr<DemoUi> d;
    QTimer m_pickerTimer, m_demoTimer;
    bool m_ready = false;
    int m_nextPickerID = 5;
    int m_progress = 0;
    int m_sampleIndex = 0;
    uint32_t m_scopeCenter = 2400;
    QVector<float> m_scopeFrame;

    void buildHeader();
    QWidget* buildButtonsPage();
    QWidget* buildSelectionPage();
    QWidget* buildValuesPage();
    QWidget* buildSignalsPage();
    QWidget* buildLoadingPage();
    void setDarkTheme(bool dark);
    void setAccentColor(const QColor& color);
    void synchronizeDemoTimers();
    void demoTick();
    void addPickerEntry();
    void resetPicker();
    void configureButton();
    void setDemoValue(double value);
    void setProgress(int value);
    void rebuildSignal();
    void updateScopeWindow();
    void setIndicatorState();
    void setIndicatorSpeed(int speed);
    void exportGraph(bool oscilloscope);
    float sampleAt(int index) const;
    void log(const QString& message);
};
#endif
