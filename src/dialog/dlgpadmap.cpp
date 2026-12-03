#include "dialog/dlgpadmap.h"

#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>

#include "moc_dlgpadmap.cpp"

namespace {
struct PadMode {
    const char* name;
    const char* pads[8];
    const char* shift[8];
};

const PadMode kPadModes[8] = {
    {
        "Hotcue",
        {"Hot cue 1", "Hot cue 2", "Hot cue 3", "Hot cue 4",
                "Hot cue 5", "Hot cue 6", "Hot cue 7", "Hot cue 8"},
        {"", "", "", "", "", "", "", ""},
    },
    {
        "Loop",
        {"1/8 beat", "1/4 beat", "1/2 beat", "1 beat",
                "2 beat", "4 beat", "8 beat", "16 beat"},
        {"1/32 beat", "1/16 beat", "32 beat", "64 beat",
                "128 beat", "256 beat", "512 beat", "512 beat"},
    },
    {
        "Slicer",
        {"Slice 1", "Slice 2", "Slice 3", "Slice 4",
                "Slice 5", "Slice 6", "Slice 7", "Slice 8"},
        {"", "", "", "", "", "", "", ""},
    },
    {
        "Sampler",
        {"Sampler 1", "Sampler 2", "Sampler 3", "Sampler 4",
                "Sampler 5", "Sampler 6", "Sampler 7", "Sampler 8"},
        {"", "", "", "", "", "", "", ""},
    },
    {
        "Pitch play",
        {"-tone", "-semitone", "+semitone", "+tone",
                "range reset", "range narrow", "range widen", "-"},
        {"", "", "", "", "", "", "", ""},
    },
    {
        "Roll",
        {"Roll 1/8", "Roll 1/4", "Roll 1/2", "Roll 1",
                "Roll 2", "Roll 4", "Roll 8", "Roll 16"},
        {"", "", "", "", "", "", "", ""},
    },
    {
        "FX",
        {"FX 1", "FX 2", "FX 3", "FX 4",
                "FX chain", "quick FX", "filter kill", "-"},
        {"cycle 1", "cycle 2", "cycle 3", "cycle 4", "", "", "", ""},
    },
    {
        "Beat jump",
        {"-1", "+1", "-2", "+2", "-4", "+4", "-8", "+8"},
        {"-16", "+16", "-32", "+32", "-64", "+64", "-128", "+128"},
    },
};
}  // namespace

DlgPadMap::DlgPadMap(QWidget* pParent)
        : QDialog(pParent),
          m_padModeDeck1(ConfigKey("[Channel1]", "pad_mode"), this),
          m_padModeDeck2(ConfigKey("[Channel2]", "pad_mode"), this) {
    setWindowTitle(tr("Inpulse 500 Pad Map"));
    setWindowFlags(windowFlags() | Qt::WindowStaysOnTopHint);
    setMinimumWidth(360);

    auto* pLayout = new QVBoxLayout(this);
    auto* pRow = new QHBoxLayout();
    pLayout->addLayout(pRow);

    m_deck1 = buildDeck(tr("Deck 1"));
    m_deck2 = buildDeck(tr("Deck 2"));
    pRow->addWidget(m_deck1.modeLabel->parentWidget());
    pRow->addWidget(m_deck2.modeLabel->parentWidget());

    connect(&m_padModeDeck1,
            &ControlProxy::valueChanged,
            this,
            [this](double value) { updateDeck(m_deck1, value); });
    connect(&m_padModeDeck2,
            &ControlProxy::valueChanged,
            this,
            [this](double value) { updateDeck(m_deck2, value); });

    // Render the initial state (0 = no mode selected yet).
    updateDeck(m_deck1, 0.0);
    updateDeck(m_deck2, 0.0);
}

DlgPadMap::DeckView DlgPadMap::buildDeck(const QString& title) {
    DeckView view;

    auto* pBox = new QGroupBox(title);
    auto* pBoxLayout = new QVBoxLayout(pBox);

    view.modeLabel = new QLabel(pBox);
    QFont modeFont = view.modeLabel->font();
    modeFont.setBold(true);
    view.modeLabel->setFont(modeFont);
    pBoxLayout->addWidget(view.modeLabel);

    for (int i = 0; i < 8; ++i) {
        auto* pLabel = new QLabel(pBox);
        view.padLabels.append(pLabel);
        pBoxLayout->addWidget(pLabel);
    }

    return view;
}

void DlgPadMap::updateDeck(const DeckView& deck, double value) {
    const int index = qRound(value) - 1;
    if (index < 0 || index >= 8) {
        deck.modeLabel->setText(tr("Mode: (none)"));
        for (QLabel* pLabel : deck.padLabels) {
            pLabel->setText(QString());
        }
        return;
    }

    const PadMode& mode = kPadModes[index];
    deck.modeLabel->setText(
            tr("Mode %1: %2").arg(index + 1).arg(QString::fromLatin1(mode.name)));

    for (int i = 0; i < 8; ++i) {
        QString text = QString("%1  %2").arg(i + 1).arg(QString::fromLatin1(mode.pads[i]));
        if (mode.shift[i][0] != '\0') {
            text += QStringLiteral("   [shift: %1]").arg(QString::fromLatin1(mode.shift[i]));
        }
        deck.padLabels[i]->setText(text);
    }
}
