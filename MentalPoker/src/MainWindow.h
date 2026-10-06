#pragma once

#include "MentalPoker.h"

#include <QMainWindow>

class QSpinBox;
class QPushButton;
class QTextEdit;
class QLabel;
class QGroupBox;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void newGame();
    void runGame();
    void showRules();

private:
    void buildUi();
    void renderResult(bool success);
    QString cardsToText(const std::vector<Card>& cards) const;

    QSpinBox* m_playersSpin;
    QPushButton* m_newGameButton;
    QPushButton* m_runButton;
    QPushButton* m_rulesButton;
    QTextEdit* m_log;
    QTextEdit* m_result;

    std::unique_ptr<MentalPoker> m_game;
};
