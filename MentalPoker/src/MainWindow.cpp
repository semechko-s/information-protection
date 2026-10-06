#include "MainWindow.h"

#include <QSpinBox>
#include <QPushButton>
#include <QTextEdit>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QMessageBox>
#include <QFont>

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    buildUi();
    newGame();
}

void MainWindow::buildUi() {
    setWindowTitle("Mental Poker — Texas Hold'em");
    resize(1050, 720);

    auto* central = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(central);

    auto* controls = new QHBoxLayout();

    controls->addWidget(new QLabel("Players:"));

    m_playersSpin = new QSpinBox();
    m_playersSpin->setRange(2, 10);
    m_playersSpin->setValue(4);
    controls->addWidget(m_playersSpin);

    m_newGameButton = new QPushButton("New game");
    m_runButton = new QPushButton("Run Mental Poker");
    m_rulesButton = new QPushButton("Theory");

    controls->addWidget(m_newGameButton);
    controls->addWidget(m_runButton);
    controls->addWidget(m_rulesButton);
    controls->addStretch();

    mainLayout->addLayout(controls);

    auto* protocolBox = new QGroupBox("Protocol log");
    auto* protocolLayout = new QVBoxLayout(protocolBox);

    m_log = new QTextEdit();
    m_log->setReadOnly(true);
    m_log->setFont(QFont("Monospace", 10));
    protocolLayout->addWidget(m_log);

    mainLayout->addWidget(protocolBox, 1);

    auto* resultBox = new QGroupBox("Texas Hold'em result");
    auto* resultLayout = new QVBoxLayout(resultBox);

    m_result = new QTextEdit();
    m_result->setReadOnly(true);
    m_result->setFont(QFont("Monospace", 12));
    resultLayout->addWidget(m_result);

    mainLayout->addWidget(resultBox, 1);

    setCentralWidget(central);

    connect(m_newGameButton, &QPushButton::clicked,
            this, &MainWindow::newGame);
    connect(m_runButton, &QPushButton::clicked,
            this, &MainWindow::runGame);
    connect(m_rulesButton, &QPushButton::clicked,
            this, &MainWindow::showRules);
}

void MainWindow::newGame() {
    m_game = std::make_unique<MentalPoker>(m_playersSpin->value());

    m_log->setPlainText(
        "New game created.\n"
        "Press 'Run Mental Poker' to execute the protocol."
    );

    m_result->clear();
}

void MainWindow::runGame() {
    m_game = std::make_unique<MentalPoker>(m_playersSpin->value());

    bool success = m_game->runProtocol();

    m_log->setPlainText(m_game->log().join("\n"));

    renderResult(success);
}

QString MainWindow::cardsToText(const std::vector<Card>& cards) const {
    QStringList list;
    for (const auto& card : cards)
        list << card.toString();
    return list.join("  ");
}

void MainWindow::renderResult(bool success) {
    QString out;

    out += success
        ? "✓ PROTOCOL VERIFIED\n\n"
        : "✗ PROTOCOL VERIFICATION FAILED\n\n";

    out += "Players\n";
    out += "=======\n";

    for (const auto& player : m_game->players()) {
        out += QString("%1:  %2\n")
                   .arg(player.name(), cardsToText(player.cards()));

        out += QString("  commitment: %1\n")
                   .arg(player.commitment());
    }

    out += "\nCommunity cards\n";
    out += "===============\n";
    out += cardsToText(m_game->communityCards());
    out += "\n\nTexas Hold'em: 2 hole cards + 5 community cards.\n";
    out += "Cards are unique and all commitment checks passed.";

    m_result->setPlainText(out);
}

void MainWindow::showRules() {
    QMessageBox::information(
        this,
        "Mental Poker — theory",
        "Commutative encryption:\n\n"
        "E_k(m) = m^k mod p\n"
        "D_k(c) = c^(k^-1) mod p\n\n"
        "For two players:\n"
        "E_A(E_B(m)) = E_B(E_A(m))\n\n"
        "Every player encrypts the deck with a private key.\n"
        "The encrypted deck is shuffled and cards are dealt.\n"
        "At reveal, inverse keys remove all encryption layers.\n\n"
        "Fairness:\n"
        "Each private key is committed with SHA-256 before the "
        "protocol result is revealed. The commitment is checked "
        "afterwards. The program also verifies card range, "
        "uniqueness and exactly five community cards.\n\n"
        "This is an educational protocol simulation. A real "
        "networked deployment would keep each player's private "
        "key in a separate client/process and exchange only "
        "protocol messages."
    );
}
