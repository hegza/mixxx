#pragma once

#include <QDialog>
#include <QLabel>
#include <QTimer>
#include <QVector>

#include "preferences/usersettings.h"

class QCloseEvent;

// A small floating, always-on-top window that shows what the 8 pads do in the
// currently selected pad mode of an Inpulse 500, per deck. Polls Mixxx control
// objects so hotcue colors, the active loop, sampler load state, and FX state
// stay live.
class DlgPadMap : public QDialog {
    Q_OBJECT
  public:
    explicit DlgPadMap(QWidget* pParent, UserSettingsPointer pConfig);

  protected:
    void closeEvent(QCloseEvent* pEvent) override;

  private:
    struct DeckView {
        QVector<QLabel*> modeSelectors;
        QVector<QLabel*> padLabels;
        QVector<QString> padTexts;
        QVector<QString> padColors;
        int currentMode = -1;
    };

    DeckView buildDeck(const QString& title);
    void refresh();
    void refreshDeck(DeckView& deck, int deckNumber);

    DeckView m_deck1;
    DeckView m_deck2;
    QTimer m_timer;
    UserSettingsPointer m_pConfig;
};
