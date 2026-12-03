#pragma once

#include <QMainWindow>
#include <functional>
#include "realtime.h"

class QVBoxLayout;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    void finish();
    Realtime *realtime() const { return m_realtime; }

private:
    // Small helpers that build a labeled control and wire it to a callback.
    // addSlider returns a setter that updates the displayed value WITHOUT firing onChange.
    std::function<void(float)> addSlider(QVBoxLayout *layout, const QString &label, float min, float max,
                   float value, int decimals, std::function<void(float)> onChange);
    void addCheckbox(QVBoxLayout *layout, const QString &label, bool value,
                     std::function<void(bool)> onChange);
    void onSaveImage();

    Realtime *m_realtime = nullptr;
};
