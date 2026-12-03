#include "dialog/dlgpadmap.h"

#include <QColor>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include "moc_dlgpadmap.cpp"

namespace {
struct PadMode {
    const char* name;
    const char* pads[8];
    const char* shift[8];
    const char* colors[8];
};

// Labels are abbreviated (grid position implies pad number). Colors follow the
// Inpulse 500 mapping's PadColorMapper / per-pad MIDI color codes.
const PadMode kPadModes[8] = {
    {"Hotcue",
     {"Cue", "Cue", "Cue", "Cue", "Cue", "Cue", "Cue", "Cue"},
     {"", "", "", "", "", "", "", ""},
     {"#FF0000", "#FF8800", "#FFFF00", "#00FF00", "#00FFFF", "#0000FF", "#FF00FF", "#FF88FF"}},
    {"Loop",
     {"1/8", "1/4", "1/2", "1", "2", "4", "8", "16"},
     {"1/32", "1/16", "32", "64", "128", "256", "512", "512"},
     {"#88FF00", "#88FF00", "#88FF00", "#88FF00", "#88FF00", "#88FF00", "#88FF00", "#88FF00"}},
    {"Slicer",
     {"Slice", "Slice", "Slice", "Slice", "Slice", "Slice", "Slice", "Slice"},
     {"", "", "", "", "", "", "", ""},
     {"#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF"}},
    {"Sampler",
     {"Smp", "Smp", "Smp", "Smp", "Smp", "Smp", "Smp", "Smp"},
     {"", "", "", "", "", "", "", ""},
     {"#FF00FF", "#FF00FF", "#FF00FF", "#FF00FF", "#FF00FF", "#FF00FF", "#FF00FF", "#FF00FF"}},
    {"Pitch",
     {"-T", "-S", "+S", "+T", "Rst", "Nrw", "Wdn", ""},
     {"", "", "", "", "", "", "", ""},
     {"#00FFFF", "#00FFFF", "#FF0000", "#FF0000", "#FF88FF", "#FF88FF", "#FF88FF", "#FF88FF"}},
    {"Roll",
     {"1/8", "1/4", "1/2", "1", "2", "4", "8", "16"},
     {"", "", "", "", "", "", "", ""},
     {"#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF", "#00FFFF"}},
    {"FX",
     {"FX1", "FX2", "FX3", "FX4", "Chn", "Qfx", "Kill", ""},
     {"Cyc", "Cyc", "Cyc", "Cyc", "", "", "", ""},
     {"#FFFF00", "#FFFF00", "#FFFF00", "#FFFF00", "#888888", "#888888", "#888888", "#888888"}},
    {"Beat jump",
     {"-1", "+1", "-2", "+2", "-4", "+4", "-8", "+8"},
     {"-16", "+16", "-32", "+32", "-64", "+64", "-128", "+128"},
     {"#00FFFF", "#00FFFF", "#0000FF", "#0000FF", "#FF8800", "#FF8800", "#FF0000", "#FF0000"}},
};

QString textColorFor(const char* bgHex) {
    const QColor c(QString::fromLatin1(bgHex));
    const int lum = (299 * c.red() + 587 * c.green() + 114 * c.blue()) / 1000;
    return lum > 150 ? QStringLiteral("#000000") : QStringLiteral("#FFFFFF");
}
}  // namespace

DlgPadMap::DlgPadMap(QWidget* pParent)
        : QDialog(pParent),
          m_padModeDeck1(ConfigKey("[Channel1]", "pad_mode"), this),
          m_padModeDeck2(ConfigKey("[Channel2]", "pad_mode"), this) {
    setWindowTitle(tr("Inpulse 500 Pad Map"));
    setWindowFlags(windowFlags() | Qt::WindowStaysOnTopHint);
    setMinimumWidth(440);

    auto* pLayout = new QVBoxLayout(this);
    auto* pRow = new QHBoxLayout();
    pLayout->addLayout(pRow);

    m_deck1 = buildDeck(tr("Deck 1"));
    m_deck2 = buildDeck(tr("Deck 2"));
    pRow->addWidget(m_deck1.modeLabel->parentWidget());
    pRow->addWidget(m_deck2.modeLabel->parentWidget());

    m_padModeDeck1.connectValueChanged(this, [this](double value) {
        updateDeck(m_deck1, value);
    });
    m_padModeDeck2.connectValueChanged(this, [this](double value) {
        updateDeck(m_deck2, value);
    });

    updateDeck(m_deck1, m_padModeDeck1.get());
    updateDeck(m_deck2, m_padModeDeck2.get());
}

DlgPadMap::DeckView DlgPadMap::buildDeck(const QString& title) {
    DeckView view;

    auto* pBox = new QGroupBox(title);
    auto* pBoxLayout = new QVBoxLayout(pBox);

    view.modeLabel = new QLabel(pBox);
    QFont modeFont = view.modeLabel->font();
    modeFont.setBold(true);
    view.modeLabel->setFont(modeFont);
    view.modeLabel->setAlignment(Qt::AlignCenter);
    pBoxLayout->addWidget(view.modeLabel);

    auto* pGrid = new QGridLayout();
    pGrid->setSpacing(4);
    pBoxLayout->addLayout(pGrid);

    for (int i = 0; i < 8; ++i) {
        auto* pLabel = new QLabel(pBox);
        pLabel->setAlignment(Qt::AlignCenter);
        pLabel->setMinimumSize(70, 44);
        view.padLabels.append(pLabel);
        pGrid->addWidget(pLabel, i / 4, i % 4);
    }

    return view;
}

void DlgPadMap::updateDeck(const DeckView& deck, double value) {
    const int index = qRound(value) - 1;
    if (index < 0 || index >= 8) {
        deck.modeLabel->setText(tr("(no mode)"));
        for (QLabel* pLabel : deck.padLabels) {
            pLabel->setText(QString());
            pLabel->setStyleSheet(QString());
        }
        return;
    }

    const PadMode& mode = kPadModes[index];
    deck.modeLabel->setText(QString::fromLatin1(mode.name));

    for (int i = 0; i < 8; ++i) {
        QLabel* pLabel = deck.padLabels[i];

        QString text = QString::fromLatin1(mode.pads[i]);
        if (mode.shift[i][0] != 0) {
            text += QStringLiteral("<br><small>^%1</small>")
                            .arg(QString::fromLatin1(mode.shift[i]));
        }
        pLabel->setTextFormat(Qt::RichText);
        pLabel->setText(text);

        pLabel->setStyleSheet(QStringLiteral(
                "background-color: %1; color: %2; border: 1px solid #000000; border-radius: 4px;")
                                      .arg(QString::fromLatin1(mode.colors[i]),
                                              textColorFor(mode.colors[i])));
    }
}
