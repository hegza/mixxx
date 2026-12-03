#pragma once

#include <QDialog>
#include <QLabel>
#include <QVector>

#include "control/controlproxy.h"

// A small floating, always-on-top window that shows what the 8 pads do in the
// currently selected pad mode of an Inpulse 500, per deck. Reads the
// [ChannelN], pad_mode control object written by the Inpulse 500 mapping.
class DlgPadMap : public QDialog {
    Q_OBJECT
  public:
    explicit DlgPadMap(QWidget* pParent = nullptr);

  private:
    struct DeckView {
        QLabel* modeLabel;
        QVector<QLabel*> padLabels;
    };

    DeckView buildDeck(const QString& title);
    void updateDeck(const DeckView& deck, double mode);

    ControlProxy m_padModeDeck1;
    ControlProxy m_padModeDeck2;
    DeckView m_deck1;
    DeckView m_deck2;
};
