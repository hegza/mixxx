#pragma once

#include <QDialog>
#include <QLabel>
#include <QTimer>
#include <QVector>

// A small floating, always-on-top window that shows what the 8 pads do in the
// currently selected pad mode of an Inpulse 500, per deck. Polls Mixxx control
// objects so hotcue colors, the active loop, and sampler load state stay live.
class DlgPadMap : public QDialog {
    Q_OBJECT
  public:
    explicit DlgPadMap(QWidget* pParent = nullptr);

  private:
    struct DeckView {
        QVector<QLabel*> modeSelectors;
        QVector<QLabel*> padLabels;
    };

    DeckView buildDeck(const QString& title);
    void refresh();
    void refreshDeck(const DeckView& deck, int deckNumber);

    DeckView m_deck1;
    DeckView m_deck2;
    QTimer m_timer;
};
