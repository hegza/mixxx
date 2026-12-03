#include "dialog/dlgpadmap.h"

#include <QColor>
#include <QGridLayout>
#include <cmath>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include "control/control.h"
#include "control/controlobject.h"
#include "moc_dlgpadmap.cpp"

namespace {
const char* const kDimColor = "#3A3A3A";
const char* const kLoopActive = "#BFFF00";
const char* const kSamplerLoaded = "#FF00FF";
const char* const kModeNames[8] = {
        "Hot cue", "Loop", "Slicer", "Sampler", "Pitch", "Roll", "FX", "Beat jump"};
const double kLoopFractions[8] = {0.125, 0.25, 0.5, 1.0, 2.0, 4.0, 8.0, 16.0};

struct PadMode {
    const char* name;
    const char* pads[8];
    const char* shift[8];
    const char* colors[8];
};

// Labels are abbreviated (grid position implies pad number). Base colors are the
// "off" state; the active pad (hotcue set / loop active / sampler loaded) is
// brightened in refreshDeck().
const PadMode kPadModes[8] = {
    {"Hotcue",
     {"Cue", "Cue", "Cue", "Cue", "Cue", "Cue", "Cue", "Cue"},
     {"", "", "", "", "", "", "", ""},
     {"#3A3A3A", "#3A3A3A", "#3A3A3A", "#3A3A3A", "#3A3A3A", "#3A3A3A", "#3A3A3A", "#3A3A3A"}},
    {"Loop",
     {"1/8", "1/4", "1/2", "1", "2", "4", "8", "16"},
     {"1/32", "1/16", "32", "64", "128", "256", "512", "512"},
     {"#3A6A00", "#3A6A00", "#3A6A00", "#3A6A00", "#3A6A00", "#3A6A00", "#3A6A00", "#3A6A00"}},
    {"Slicer",
     {"Slice", "Slice", "Slice", "Slice", "Slice", "Slice", "Slice", "Slice"},
     {"", "", "", "", "", "", "", ""},
     {"#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF"}},
    {"Sampler",
     {"Smp", "Smp", "Smp", "Smp", "Smp", "Smp", "Smp", "Smp"},
     {"", "", "", "", "", "", "", ""},
     {"#3A3A3A", "#3A3A3A", "#3A3A3A", "#3A3A3A", "#3A3A3A", "#3A3A3A", "#3A3A3A", "#3A3A3A"}},
    {"Pitch",
     {"♭♭/-2", "♭/-7", "♯/+7", "♯♯/+2", "Reset", "Narrow", "Widen", ""},
     {"", "", "", "", "", "", "", ""},
     {"#00FFFF", "#00FFFF", "#FF0000", "#FF0000", "#FF88FF", "#FF88FF", "#FF88FF", "#FF88FF"}},
    {"Roll",
     {"1/8", "1/4", "1/2", "1", "2", "4", "8", "16"},
     {"", "", "", "", "", "", "", ""},
     {"#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF"}},
    {"FX",
     {"E1", "E2", "E3", "FX1", "Prev", "Next", "Kill", "FX2"},
     {"Cyc", "Cyc", "Cyc", "", "", "", "", ""},
     {"#FFFF00", "#FFFF00", "#FFFF00", "#888888", "#88FF00", "#88FF00", "#888888", "#888888"}},
    {"Beat jump",
     {"-1", "+1", "-2", "+2", "-4", "+4", "-8", "+8"},
     {"-16", "+16", "-32", "+32", "-64", "+64", "-128", "+128"},
     {"#00FFFF", "#00FFFF", "#0000FF", "#0000FF", "#FF8800", "#FF8800", "#FF0000", "#FF0000"}},
};

double readCo(const QString& group, const QString& key) {
    const ControlObject* co = ControlObject::getControl(ConfigKey(group, key));
    return co == nullptr ? 0.0 : co->get();
}

QString colorToHex(double value) {
    const int rgb = static_cast<int>(value) & 0xFFFFFF;
    return QStringLiteral("#%1").arg(rgb, 6, 16, QLatin1Char('0'));
}

double relativeLuminance(const QColor& c) {
    auto channel = [](int v) {
        const double d = v / 255.0;
        return d <= 0.03928 ? d / 12.92 : std::pow((d + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * channel(c.red()) + 0.7152 * channel(c.green()) + 0.0722 * channel(c.blue());
}

// Picks black or white text for the best WCAG contrast ratio against the bg.
QString textColorFor(const QString& bgHex) {
    const double bgLum = relativeLuminance(QColor(bgHex));
    const double blackContrast = (bgLum + 0.05) / 0.05;
    const double whiteContrast = 1.05 / (bgLum + 0.05);
    return whiteContrast > blackContrast ? QStringLiteral("#FFFFFF") : QStringLiteral("#000000");
}
}  // namespace

DlgPadMap::DlgPadMap(QWidget* pParent)
        : QDialog(pParent) {
    setWindowTitle(tr("Inpulse 500 Pad Map"));
    setWindowFlags(windowFlags() | Qt::WindowStaysOnTopHint);
    setMinimumWidth(520);

    auto* pLayout = new QVBoxLayout(this);
    auto* pRow = new QHBoxLayout();
    pLayout->addLayout(pRow);

    m_deck1 = buildDeck(tr("Deck 1"));
    m_deck2 = buildDeck(tr("Deck 2"));
    pRow->addWidget(m_deck1.modeSelectors[0]->parentWidget());
    pRow->addWidget(m_deck2.modeSelectors[0]->parentWidget());

    m_timer.setInterval(150);
    connect(&m_timer, &QTimer::timeout, this, [this]() { refresh(); });
    m_timer.start();

    refresh();
}

DlgPadMap::DeckView DlgPadMap::buildDeck(const QString& title) {
    DeckView view;

    auto* pBox = new QGroupBox(title);
    auto* pBoxLayout = new QVBoxLayout(pBox);

    // Mode selector: 2x4 (top row = modes 1-4, bottom row = shift modes 5-8).
    auto* pModeGrid = new QGridLayout();
    pModeGrid->setSpacing(3);
    pBoxLayout->addLayout(pModeGrid);
    for (int i = 0; i < 8; ++i) {
        auto* pLabel = new QLabel(QString::fromUtf8(kModeNames[i]), pBox);
        pLabel->setAlignment(Qt::AlignCenter);
        view.modeSelectors.append(pLabel);
        pModeGrid->addWidget(pLabel, i / 4, i % 4);
    }

    // Pads: 2x4.
    auto* pGrid = new QGridLayout();
    pGrid->setSpacing(4);
    pBoxLayout->addLayout(pGrid);
    for (int i = 0; i < 8; ++i) {
        auto* pLabel = new QLabel(pBox);
        pLabel->setAlignment(Qt::AlignCenter);
        pLabel->setMinimumSize(64, 44);
        view.padLabels.append(pLabel);
        pGrid->addWidget(pLabel, i / 4, i % 4);
    }

    return view;
}

void DlgPadMap::refresh() {
    refreshDeck(m_deck1, 1);
    refreshDeck(m_deck2, 2);
}

void DlgPadMap::refreshDeck(const DeckView& deck, int deckNumber) {
    const QString group = QStringLiteral("[Channel%1]").arg(deckNumber);
    const int mode = qRound(readCo(group, "pad_mode"));
    const bool trackLoaded = readCo(group, "track_loaded") > 0.0;

    for (int i = 0; i < 8; ++i) {
        const bool active = (mode == i + 1);
        deck.modeSelectors[i]->setStyleSheet(active
                        ? QStringLiteral(
                                  "color:#fff; background-color:#505050; border:1px solid #aaa; border-radius:3px; padding:2px 4px;")
                        : QStringLiteral("color:#888; padding:2px 4px;"));
    }

    if (mode < 1 || mode > 8) {
        for (QLabel* p : deck.padLabels) {
            p->setText(QString());
            p->setStyleSheet(QString());
        }
        return;
    }

    const PadMode& m = kPadModes[mode - 1];

    for (int i = 0; i < 8; ++i) {
        QString color = QString::fromUtf8(m.colors[i]);

        if (mode == 1) {
            // Hotcue: track's color, dim when unset or no track.
            if (trackLoaded) {
                const double c = readCo(group, QStringLiteral("hotcue_%1_color").arg(i + 1));
                color = (c > 0.0) ? colorToHex(c) : QString::fromLatin1(kDimColor);
            } else {
                color = QString::fromLatin1(kDimColor);
            }
        } else if (mode == 2) {
            // Loop: brighten the pad matching the active loop length.
            const bool loopOn = readCo(group, "loop_enabled") > 0.0;
            const double size = readCo(group, "beatloop_size");
            if (loopOn && qFuzzyCompare(size, kLoopFractions[i])) {
                color = QString::fromLatin1(kLoopActive);
            }
        } else if (mode == 4) {
            // Sampler: purple only on loaded sample decks.
            const double loaded = readCo(QStringLiteral("[Sampler%1]").arg(i + 1), "track_loaded");
            color = (loaded > 0.0) ? QString::fromLatin1(kSamplerLoaded) : QString::fromLatin1(kDimColor);
        } else if (mode == 7 && i == 6) {
            // FX filter kill: green when active, red when killed.
            const QString quickFxGroup =
                    QStringLiteral("[QuickEffectRack1_[Channel%1]]").arg(deckNumber);
            const bool quickFxOn = readCo(quickFxGroup, "enabled") > 0.0;
            color = quickFxOn ? QStringLiteral("#00FF00") : QStringLiteral("#FF0000");
        }

        QLabel* pLabel = deck.padLabels[i];
        QString text = QString::fromUtf8(m.pads[i]);
        if (m.shift[i][0] != 0) {
            text += QStringLiteral("<br><small>^%1</small>").arg(QString::fromUtf8(m.shift[i]));
        }
        pLabel->setTextFormat(Qt::RichText);
        pLabel->setText(text);
        pLabel->setStyleSheet(QStringLiteral(
                "background-color: %1; color: %2; border: 1px solid #000000; border-radius: 4px;")
                                      .arg(color, textColorFor(color)));
    }
}
