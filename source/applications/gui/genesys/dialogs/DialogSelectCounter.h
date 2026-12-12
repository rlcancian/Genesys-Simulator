#ifndef DIALOGSELECTCOUNTER_H
#define DIALOGSELECTCOUNTER_H

#include <QDialog>
#include <QComboBox>
#include <QPushButton>

#include "../../../../kernel/simulator/essentialPlugins/Counter.h"
class DialogSelectCounter : public QDialog {
    Q_OBJECT

public:
    explicit DialogSelectCounter(QWidget *parent = nullptr);

    Plugins::Counter* selectedIndex() const;
    void setCounterItems(QList<Plugins::Counter *> *counters, Plugins::Counter *counter);

private slots:
    void onOkClicked();
    void onCancelClicked();

private:
    QComboBox *comboBox;
    QPushButton *okButton;
    QPushButton *cancelButton;
    QMap<int, Plugins::Counter*> indexToCounter;
};

#endif // DIALOGSELECTCOUNTER_H
