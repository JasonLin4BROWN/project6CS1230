#include "mainwindow.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QVBoxLayout>
#include <cmath>

#include "settings.h"

MainWindow::MainWindow(QWidget *parent) : QMainWindow(parent) {

    QWidget *central = new QWidget(this);
    QHBoxLayout *root = new QHBoxLayout(central);
    setCentralWidget(central);

    // ---------------- Side panel ----------------
    QWidget *panel = new QWidget;
    QVBoxLayout *side = new QVBoxLayout(panel);
    side->setAlignment(Qt::AlignTop);

    QScrollArea *scroll = new QScrollArea;
    scroll->setWidget(panel);
    scroll->setWidgetResizable(true);
    scroll->setFixedWidth(300);

    m_realtime = new Realtime;
    root->addWidget(scroll);
    root->addWidget(m_realtime, 1);


    // ---- Sun + shadows ----
    QGroupBox *shadowBox = new QGroupBox("Sun + shadow mapping");
    QVBoxLayout *shadow = new QVBoxLayout(shadowBox);
    addCheckbox(shadow, "Shadows", settings.shadowsEnabled,
                [](bool b) { settings.shadowsEnabled = b; });
    addCheckbox(shadow, "Show sun in sky", settings.showSun,
                [](bool b) { settings.showSun = b; });
    auto setAzimuth = addSlider(shadow, "Sun azimuth (deg)", 0, 360, settings.sunAzimuth, 0,
                                [](float v) { settings.sunAzimuth = v; });
    auto setElevation = addSlider(shadow, "Sun elevation (deg)", -80, 89, settings.sunElevation, 0,
                                  [](float v) { settings.sunElevation = v; });
    QLabel *sunHelp = new QLabel("Or in the viewport: right-drag, or arrow keys (Shift = fine)");
    sunHelp->setWordWrap(true);
    shadow->addWidget(sunHelp);


    // Keep the sliders in sync when the sun is moved from the viewport.
    m_realtime->setSunMovedCallback([setAzimuth, setElevation]() {
        setAzimuth(settings.sunAzimuth);
        setElevation(settings.sunElevation);
    });

    QComboBox *mapSize = new QComboBox;
    const int sizes[] = { 256, 512, 1024, 2048, 4096 };
    for (int s : sizes) mapSize->addItem(QString("%1 x %1").arg(s), s);
    mapSize->setCurrentIndex(mapSize->findData(settings.shadowMapSize));
    shadow->addWidget(new QLabel("Shadow map resolution"));
    shadow->addWidget(mapSize);
    connect(mapSize, &QComboBox::currentIndexChanged, this, [this, mapSize](int i) {
        settings.shadowMapSize = mapSize->itemData(i).toInt();
        m_realtime->settingsChanged();
    });

    addCheckbox(shadow, "Cull front faces in shadow pass", settings.shadowCullFront,
                [](bool b) { settings.shadowCullFront = b; });
    addSlider(shadow, "PCF radius (0 = hard)", 0, 4, settings.pcfRadius, 0,
              [](float v) { settings.pcfRadius = int(v); });
    addSlider(shadow, "Bias (min)", 0, 0.03f, settings.shadowBiasMin, 4,
              [](float v) { settings.shadowBiasMin = v; });
    addSlider(shadow, "Bias (slope)", 0, 0.03f, settings.shadowBiasSlope, 4,
              [](float v) { settings.shadowBiasSlope = v; });
    side->addWidget(shadowBox);

    // ---- HDR / bloom ----
    QGroupBox *bloomBox = new QGroupBox("HDR + Bloom");
    QVBoxLayout *bloom = new QVBoxLayout(bloomBox);
    addCheckbox(bloom, "Bloom", settings.bloomEnabled,
                [](bool b) { settings.bloomEnabled = b; });
    addSlider(bloom, "Threshold", 0, 4, settings.bloomThreshold, 2,
              [](float v) { settings.bloomThreshold = v; });
    addSlider(bloom, "Knee (soft threshold)", 0, 1, settings.bloomKnee, 2,
              [](float v) { settings.bloomKnee = v; });
    addSlider(bloom, "Strength", 0, 2, settings.bloomStrength, 2,
              [](float v) { settings.bloomStrength = v; });
    addSlider(bloom, "Scatter (spread)", 0, 1, settings.bloomScatter, 2,
              [](float v) { settings.bloomScatter = v; });
    addSlider(bloom, "Filter radius", 0.001f, 0.02f, settings.bloomRadius, 3,
              [](float v) { settings.bloomRadius = v; });
    addSlider(bloom, "Exposure", 0.1f, 4, settings.exposure, 2,
              [](float v) { settings.exposure = v; });

    QComboBox *tonemap = new QComboBox;
    tonemap->addItems({ "ACES", "Reinhard" });
    tonemap->setCurrentIndex(settings.tonemapper);
    bloom->addWidget(new QLabel("Tonemapper"));
    bloom->addWidget(tonemap);
    connect(tonemap, &QComboBox::currentIndexChanged, this, [this](int i) {
        settings.tonemapper = i;
        m_realtime->settingsChanged();
    });
    side->addWidget(bloomBox);

    // Toon
    QGroupBox *toonBox = new QGroupBox("Toon shading");
    QVBoxLayout *toon = new QVBoxLayout(toonBox);
    addSlider(toon, "Bands", 1, 6, settings.toonBands, 0,
              [](float v) { settings.toonBands = int(v); });
    addSlider(toon, "Rim strength", 0, 4, settings.rimStrength, 2,
              [](float v) { settings.rimStrength = v; });
    addSlider(toon, "Emissive strength", 0, 20, settings.emissiveStrength, 1,
              [](float v) { settings.emissiveStrength = v; });
    side->addWidget(toonBox);

    // ---- Camera / debug ----
    QGroupBox *camBox = new QGroupBox("Camera + Debug");
    QVBoxLayout *cam = new QVBoxLayout(camBox);
    addCheckbox(cam, "Auto spin", settings.autoSpin,
                [](bool b) { settings.autoSpin = b; });
    addSlider(cam, "Near plane", 0.01f, 10, settings.nearPlane, 2,
              [](float v) { settings.nearPlane = v; });
    addSlider(cam, "Far plane", 1, 100, settings.farPlane, 1,
              [](float v) { settings.farPlane = v; });

    QComboBox *debug = new QComboBox;
    debug->addItems({ "0  Final", "1  Depth buffer", "2  Normals", "3  Bloom only", "4  Shadow map" });
    cam->addWidget(new QLabel("Debug view"));
    cam->addWidget(debug);
    connect(debug, &QComboBox::currentIndexChanged, this, [this](int i) {
        settings.debugView = i;
        m_realtime->settingsChanged();
    });

    QPushButton *save = new QPushButton("Save image");
    cam->addWidget(save);
    connect(save, &QPushButton::clicked, this, &MainWindow::onSaveImage);

    QLabel *help = new QLabel(
        "<b>Controls</b><br>"
        "Drag: rotate (orbit) / look (FP)<br>"
        "Right-drag / arrow keys: move the sun<br>"
        "Scroll: zoom<br>"
        "C: toggle orbit / first-person<br>"
        "WASD + Space/Cmd(Ctrl): fly (FP)<br>"
        "0-4: debug views");
    help->setWordWrap(true);
    cam->addWidget(help);
    side->addWidget(camBox);

    m_realtime->setFocus();
}

void MainWindow::finish() {
    m_realtime->finish();
}

void MainWindow::onSaveImage() {
    QString path = QFileDialog::getSaveFileName(this, "Save image", "student_outputs/untitled.png",
                                                "Images (*.png)");
    if (path.isEmpty()) return;
    if (!path.endsWith(".png", Qt::CaseInsensitive)) path += ".png";
    const qreal dpr = m_realtime->devicePixelRatio();
    m_realtime->saveImage(path, int(m_realtime->width() * dpr), int(m_realtime->height() * dpr));
}

// [Adapted from Project 5 stencil] slider + spinbox pairs (the stencil's mainwindow pattern).
std::function<void(float)> MainWindow::addSlider(QVBoxLayout *layout, const QString &label, float min, float max,
                                                 float value, int decimals, std::function<void(float)> onChange) {
    const int STEPS = 1000;
    QLabel *name = new QLabel(label);
    QSlider *slider = new QSlider(Qt::Horizontal);
    slider->setRange(0, STEPS);
    QDoubleSpinBox *spin = new QDoubleSpinBox;
    spin->setRange(min, max);
    spin->setDecimals(decimals);
    spin->setSingleStep(decimals == 0 ? 1.0 : std::pow(10.0, -decimals));
    spin->setFixedWidth(80);

    auto toSlider = [=](double v) { return int((v - min) / (max - min) * STEPS + 0.5); };
    auto fromSlider = [=](int s) { return min + (max - min) * float(s) / STEPS; };

    slider->setValue(toSlider(value));
    spin->setValue(value);

    QHBoxLayout *row = new QHBoxLayout;
    row->addWidget(slider, 1);
    row->addWidget(spin);
    layout->addWidget(name);
    layout->addLayout(row);

    connect(slider, &QSlider::valueChanged, this, [=](int s) {
        float v = fromSlider(s);
        if (decimals == 0) v = std::round(v);
        spin->blockSignals(true);
        spin->setValue(v);
        spin->blockSignals(false);
        onChange(v);
        m_realtime->settingsChanged();
    });
    connect(spin, &QDoubleSpinBox::valueChanged, this, [=](double v) {
        slider->blockSignals(true);
        slider->setValue(toSlider(v));
        slider->blockSignals(false);
        onChange(float(v));
        m_realtime->settingsChanged();
    });

    // Display-only setter (no onChange / settingsChanged): used to mirror external changes.
    return [=](float v) {
        slider->blockSignals(true);
        spin->blockSignals(true);
        spin->setValue(v);
        slider->setValue(toSlider(v));
        spin->blockSignals(false);
        slider->blockSignals(false);
    };
}

void MainWindow::addCheckbox(QVBoxLayout *layout, const QString &label, bool value,
                             std::function<void(bool)> onChange) {
    QCheckBox *box = new QCheckBox(label);
    box->setChecked(value);
    layout->addWidget(box);
    connect(box, &QCheckBox::toggled, this, [=](bool b) {
        onChange(b);
        m_realtime->settingsChanged();
    });
}
