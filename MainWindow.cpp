#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

#include "MainWindow.h"
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QTimer>
#include <QFrame>
#include <QMessageBox>
#include <QEasingCurve>
#include <QFile>
#include <QByteArray>
#include <QDir>
#include <QUrl>
#include <QtEndian>
#include <QEvent>
#include <cmath>

// ==================== GameCellWidget (رسم X و O والأرقام والحروف بـ QPainter) ====================
GameCellWidget::GameCellWidget(int r, int c, QWidget* parent)
    : QWidget(parent), m_row(r), m_col(c) {
    setCursor(Qt::PointingHandCursor);
}

void GameCellWidget::setCellContent(const QString& text, const QString& kind) {
    m_text = text;
    m_kind = kind;
    update();
}

void GameCellWidget::setHovered(bool h) {
    m_hovered = h;
    update();
}

void GameCellWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        emit clicked(m_row, m_col);
    }
    QWidget::mousePressEvent(event);
}

void GameCellWidget::enterEvent(QEnterEvent* event) {
    setHovered(true);
    QWidget::enterEvent(event);
}

void GameCellWidget::leaveEvent(QEvent* event) {
    setHovered(false);
    QWidget::leaveEvent(event);
}

void GameCellWidget::paintEvent(QPaintEvent* event) {
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QColor colBgBase("#0D3B66");
    const QColor colBgHover("#6C2E7B");
    const QColor colBorderIdle("#1FA7A6");
    const QColor colBorderHover("#FFC857");
    const QColor colX("#E75480");
    const QColor colO("#8B7FD6");
    const QColor colGold("#FFC857");
    const QColor colPeach("#FFD8C7");

    QRectF box = rect().adjusted(2.0, 2.0, -2.0, -2.0);
    qreal radius = qMin(width(), height()) * 0.18;

    QColor bg = m_hovered ? colBgHover : colBgBase;
    QColor border = m_hovered ? colBorderHover : colBorderIdle;
    if (m_kind == "X") border = colX;
    else if (m_kind == "O") border = colO;

    QPainterPath cardPath;
    cardPath.addRoundedRect(box, radius, radius);
    p.fillPath(cardPath, bg);

    QPen borderPen(border, m_hovered ? 2.6 : 2.0);
    p.setPen(borderPen);
    p.drawPath(cardPath);

    qreal side = qMin(width(), height());
    qreal pad = side * 0.25;
    qreal strokeW = qMax(3.5, side * 0.085);

    if (m_kind == "X") {
        QPen pen(colX, strokeW, Qt::SolidLine, Qt::RoundCap);
        p.setPen(pen);
        p.drawLine(QPointF(pad, pad), QPointF(width() - pad, height() - pad));
        p.drawLine(QPointF(width() - pad, pad), QPointF(pad, height() - pad));
    }
    else if (m_kind == "O") {
        QPen pen(colO, strokeW, Qt::SolidLine, Qt::RoundCap);
        p.setPen(pen);
        QRectF circleRect(pad, pad, width() - 2.0 * pad, height() - 2.0 * pad);
        p.drawEllipse(circleRect);
    }
    else if (!m_text.isEmpty()) {
        QFont f = font();
        f.setBold(true);
        f.setPointSizeF(side * 0.34);
        p.setFont(f);
        p.setPen((m_kind == "NUM_ODD") ? colX : ((m_kind == "NUM_EVEN") ? colO : (m_text == "?" ? colGold : colPeach)));
        p.drawText(rect(), Qt::AlignCenter, m_text);
    }
}

// ==================== MainWindow ====================
MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent) {
    initGamesCatalog();
    setupUi();
    applyPaletteStyleSheet();
    if (centralStack && startScreenPage) {
        centralStack->setCurrentWidget(startScreenPage);
    }
}

void MainWindow::initGamesCatalog() {
    gamesCatalog = {
        { GameId::NUMERICAL, "Numerical", "NUMERICAL TIC-TAC-TOE",
          "3x3 Grid • Sum any line to 15",
          "Player 1 uses odd numbers (1,3,5,7,9).\nPlayer 2 uses even numbers (2,4,6,8).\nSelect a number below, then click a cell.",
          true, false },

        { GameId::MEMORY, "Memory", "MEMORY TIC-TAC-TOE",
          "3x3 Hidden Grid • Match 3-in-a-row",
          "Placed marks are hidden as '?'.\nMatch History stays hidden until the match ends, then reveals all moves!",
          true, false },

        { GameId::SUS, "SUS", "SUS TIC-TAC-TOE",
          "3x3 Grid • Form S-U-S sequences",
          "Player 1 places 'S', Player 2 places 'U'.\nEvery S-U-S formed scores 1 point. Highest score wins!",
          true, true },

        { GameId::FOUR_IN_A_ROW, "Four in a\nRow", "FOUR IN A ROW",
          "6x7 Gravity Grid • Connect 4",
          "Click any column to drop your piece to the lowest empty row.\nFirst to connect 4 wins!",
          true, false },

        { GameId::MISERE, "Misere", "MISÈRE TIC-TAC-TOE",
          "3x3 Grid • Avoid 3-in-a-row",
          "Reverse Tic-Tac-Toe: if you complete 3-in-a-row of your own mark, you lose!",
          true, true },

        { GameId::FIVE_BY_FIVE, "5x5\nTic-Tac-Toe", "5x5 TIC-TAC-TOE",
          "Play 24 moves • Count 3-in-a-row triplets",
          "Most 3-in-a-row triplets after 24 moves wins the game.",
          true, true },

        { GameId::WORD, "Word", "WORD TIC-TAC-TOE",
          "3x3 Dictionary Grid • 3-Letter Words",
          "Pick a letter (A-Z) below and place it on the grid.\nFirst to form a valid 3-letter word wins!",
          true, true },

        { GameId::DIAMOND, "Diamond", "DIAMOND TIC-TAC-TOE",
          "5x5 Diamond Grid • 3 & 4 in a row",
          "Play inside the diamond cells. Win by forming both a line of 3 and a line of 4 in different directions.",
          true, true },

        { GameId::FOUR_BY_FOUR, "4x4 Move", "FOUR BY FOUR TIC-TAC-TOE",
          "4x4 Grid • Slide pieces 1 step",
          "Click one of your pieces, then click an adjacent empty cell (up/down/left/right).\nFirst to get 3-in-a-row wins!",
          true, true },

        { GameId::GAME_10_PYRAMID, "Pyramid", "PYRAMID TIC-TAC-TOE",
          "3x5 Pyramid Grid • 3-in-a-row wins",
          "Place marks inside the 9 pyramid cells.\nFirst to align 3 marks horizontally, vertically, or diagonally wins!",
          true, true },

        { GameId::GAME_11_INFINITY, "Infinity", "INFINITY TIC-TAC-TOE",
          "3x3 Grid • Oldest mark vanishes after 6 moves",
          "Only 6 marks stay on the board; from the 7th move onward, the oldest mark vanishes!",
          true, true } 
    };
}
QIcon MainWindow::buildGameIcon(GameId id) const {
    const int sz = 64;
    QPixmap pm(sz, sz);
    pm.fill(Qt::transparent);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);

    // هالة سينمائية ناعمة خلف الأيقونة
    QRadialGradient aura(32.0, 32.0, 30.0);
    aura.setColorAt(0.0, QColor(255, 200, 87, 55));
    aura.setColorAt(0.65, QColor(31, 167, 166, 28));
    aura.setColorAt(1.0, QColor(13, 59, 102, 0));
    p.setBrush(aura);
    p.setPen(Qt::NoPen);
    p.drawEllipse(QRectF(2.0, 2.0, 60.0, 60.0));

    // إطار سينمائي خفيف
    QLinearGradient frameGrad(8.0, 8.0, 56.0, 56.0);
    frameGrad.setColorAt(0.0, QColor("#FFC857"));
    frameGrad.setColorAt(1.0, QColor("#FF8A5B"));

    QPen pen(frameGrad, 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(QColor(13, 59, 102, 130));
    p.drawRoundedRect(QRectF(7.0, 7.0, 50.0, 50.0), 14.0, 14.0);

    QPen glyphPen(QColor("#FFC857"), 3.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(glyphPen);
    p.setBrush(Qt::NoBrush);

    if (id == GameId::FOUR_BY_FOUR) {
        for (int i = 0; i <= 4; ++i) {
            qreal pos = 14.0 + i * 9.0;
            p.drawLine(QPointF(pos, 14.0), QPointF(pos, 50.0));
            p.drawLine(QPointF(14.0, pos), QPointF(50.0, pos));
        }
    }
    else if (id == GameId::GAME_10_PYRAMID) {
        QPolygonF tri;
        tri << QPointF(32.0, 14.0) << QPointF(51.0, 48.0) << QPointF(13.0, 48.0);
        p.setBrush(QColor(255, 200, 87, 35));
        p.drawPolygon(tri);
    }
    else if (id == GameId::FOUR_IN_A_ROW) {
        p.drawRoundedRect(QRectF(13.0, 15.0, 38.0, 34.0), 6.0, 6.0);
        p.setBrush(QColor("#FF8A5B"));
        p.setPen(Qt::NoPen);
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                p.drawEllipse(QPointF(21.0 + c * 11.0, 22.0 + r * 9.5), 3.4, 3.4);
            }
        }
    }
    else if (id == GameId::MEMORY) {
        QFont f = p.font();
        f.setBold(true);
        f.setPointSize(24);
        p.setFont(f);
        p.setPen(QColor("#FFC857"));
        p.drawText(pm.rect(), Qt::AlignCenter, "?");
    }
    else if (id == GameId::WORD) {
        QFont f = p.font();
        f.setBold(true);
        f.setPointSize(20);
        p.setFont(f);
        p.setPen(QColor("#FFC857"));
        p.drawText(pm.rect(), Qt::AlignCenter, "W");
    }
    else if (id == GameId::NUMERICAL) {
        QFont f = p.font();
        f.setBold(true);
        f.setPointSize(16);
        p.setFont(f);
        p.setPen(QColor("#FFC857"));
        p.drawText(pm.rect(), Qt::AlignCenter, "15");
    }
    else if (id == GameId::GAME_11_INFINITY) {
        p.setPen(QPen(QColor("#FFC857"), 3.4, Qt::SolidLine, Qt::RoundCap));
        p.drawEllipse(QPointF(23.5, 32.0), 9.5, 7.5);
        p.drawEllipse(QPointF(40.5, 32.0), 9.5, 7.5);
    }
    else {
        p.setPen(QPen(QColor("#E75480"), 3.2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(16.0, 17.0), QPointF(28.0, 29.0));
        p.drawLine(QPointF(28.0, 17.0), QPointF(16.0, 29.0));

        p.setPen(QPen(QColor("#8B7FD6"), 3.2));
        p.drawEllipse(QRectF(36.0, 17.0, 12.0, 12.0));
        p.drawEllipse(QRectF(16.0, 35.0, 12.0, 12.0));

        p.setPen(QPen(QColor("#FFC857"), 3.2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(36.0, 35.0), QPointF(48.0, 47.0));
        p.drawLine(QPointF(48.0, 35.0), QPointF(36.0, 47.0));
    }

    return QIcon(pm);
}

void MainWindow::setupUi() {
    setWindowTitle("FCAI Board Games Arena");
    resize(1340, 800);

    auto* central = new QWidget(this);
    central->setObjectName("CentralRoot");
    setCentralWidget(central);

    auto* rootLayout = new QVBoxLayout(central);
    rootLayout->setContentsMargins(22, 16, 22, 22);
    rootLayout->setSpacing(16);

    centralStack = new QStackedWidget(central);
    rootLayout->addWidget(centralStack, 1);

    // ==================== 0. شاشة البداية الكبيرة بكل الألعاب ====================
    startScreenPage = new QWidget(centralStack);
    startScreenPage->setObjectName("StartScreenPage");
    auto* startOuterLayout = new QVBoxLayout(startScreenPage);
    startOuterLayout->setContentsMargins(12, 12, 12, 12);
    startOuterLayout->setSpacing(18);

    auto* startHeaderCard = new QFrame(startScreenPage);
    startHeaderCard->setObjectName("PanelCard");
    auto* startHeaderLayout = new QVBoxLayout(startHeaderCard);
    startHeaderLayout->setContentsMargins(24, 18, 24, 18);
    startHeaderLayout->setSpacing(6);

    auto* welcomeTitle = new QLabel("FCAI BOARD GAMES ARENA", startHeaderCard);
    welcomeTitle->setObjectName("GameTitle");
    welcomeTitle->setAlignment(Qt::AlignCenter);

    auto* welcomeSub = new QLabel("Choose a game to enter the arena", startHeaderCard);
    welcomeSub->setObjectName("GameSubtitle");
    welcomeSub->setAlignment(Qt::AlignCenter);

    startHeaderLayout->addWidget(welcomeTitle);
    startHeaderLayout->addWidget(welcomeSub);
    startOuterLayout->addWidget(startHeaderCard);

    auto* startGridCard = new QFrame(startScreenPage);
    startGridCard->setObjectName("PanelCard");
    auto* startGridCardLayout = new QVBoxLayout(startGridCard);
    startGridCardLayout->setContentsMargins(24, 24, 24, 24);

    auto* startGamesGrid = new QGridLayout();
    startGamesGrid->setSpacing(18);

    const int colsCount = 4;
    const int totalGames = static_cast<int>(gamesCatalog.size());
    const int fullRowsEnd = (totalGames / colsCount) * colsCount; // أول 8 كروت (صفين × 4)

    auto createGameCardButton = [this](int idx) -> QPushButton* {
        const auto& g = gamesCatalog[idx];
        auto* cardBtn = new QPushButton(startScreenPage);
        cardBtn->setObjectName("StartGameCardBtn");
        cardBtn->setIcon(buildGameIcon(g.id));
        cardBtn->setIconSize(QSize(64, 64));
        cardBtn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        cardBtn->setMinimumHeight(132);
        cardBtn->setCursor(Qt::PointingHandCursor);

        QString titleText = g.shortName;
        titleText.replace('\n', ' ');
        if (!g.isImplemented) {
            titleText += "\n(Coming Soon)";
        }
        cardBtn->setText("   " + titleText);

        connect(cardBtn, &QPushButton::clicked, this, [this, idx]() {
            playButtonClickSound();
            onGameSelected(idx);
            if (gamesCatalog[idx].isImplemented && centralStack && arenaPage) {
                centralStack->setCurrentWidget(arenaPage);
            }
            });
        return cardBtn;
        };

    for (int i = 0; i < fullRowsEnd; ++i) {
        startGamesGrid->addWidget(createGameCardButton(i), i / colsCount, i % colsCount);
    }

    if (fullRowsEnd < totalGames) {
        auto* lastRowLayout = new QHBoxLayout();
        lastRowLayout->setSpacing(18);
        lastRowLayout->addStretch(1);
        for (int i = fullRowsEnd; i < totalGames; ++i) {
            QPushButton* b = createGameCardButton(i);
            b->setMinimumWidth(260);
            lastRowLayout->addWidget(b, 1);
        }
        lastRowLayout->addStretch(1);
        startGamesGrid->addLayout(lastRowLayout, fullRowsEnd / colsCount, 0, 1, colsCount);
    }

    startGridCardLayout->addLayout(startGamesGrid);
    startOuterLayout->addWidget(startGridCard, 1);

    // ==================== صفحة اللعب الحالية ====================
    arenaPage = new QWidget(centralStack);
    auto* arenaLayout = new QVBoxLayout(arenaPage);
    arenaLayout->setContentsMargins(0, 0, 0, 0);
    arenaLayout->setSpacing(16);

    // ==================== 1. شريط الألعاب العلوي المنسدل ====================
    topDrawer = new QWidget(arenaPage);
    topDrawer->setObjectName("TopDrawer");
    topDrawer->setMaximumHeight(0);

    auto* drawerLayout = new QHBoxLayout(topDrawer);
    drawerLayout->setContentsMargins(16, 10, 16, 10);
    drawerLayout->setSpacing(8);

    auto* brandLabel = new QLabel("FCAI BOARD\nGAMES", topDrawer);
    brandLabel->setObjectName("BrandTitle");
    drawerLayout->addWidget(brandLabel);

    for (int i = 0; i < static_cast<int>(gamesCatalog.size()); ++i) {
        auto* btn = new QPushButton(gamesCatalog[i].shortName, topDrawer);
        btn->setObjectName("GameTabBtn");
        btn->setCheckable(true);
        btn->setIcon(buildGameIcon(gamesCatalog[i].id));
        btn->setIconSize(QSize(26, 26));
        btn->setFixedSize(96, 72);
        btn->setCursor(Qt::PointingHandCursor);
        if (!gamesCatalog[i].isImplemented) {
            btn->setToolTip("Coming soon");
        }
        connect(btn, &QPushButton::clicked, this, [this, i]() {
            playButtonClickSound();
            onGameSelected(i);
            });
        gameSelectorButtons.push_back(btn);
        drawerLayout->addWidget(btn);
    }

    drawerAnim = new QPropertyAnimation(topDrawer, "maximumHeight", this);
    drawerAnim->setDuration(260);
    drawerAnim->setEasingCurve(QEasingCurve::OutCubic);

    arenaLayout->addWidget(topDrawer);

    // ==================== 2. منطقة اللعب الرئيسية (3 أعمدة) ====================
    auto* mainColumnsLayout = new QHBoxLayout();
    mainColumnsLayout->setSpacing(20);
    arenaLayout->addLayout(mainColumnsLayout, 1);

    // ---------- العمود الأيسر ----------
    auto* leftCard = new QFrame(arenaPage);
    leftCard->setObjectName("PanelCard");
    leftCard->setFixedWidth(330);
    auto* leftLayout = new QVBoxLayout(leftCard);
    leftLayout->setContentsMargins(20, 20, 20, 20);
    leftLayout->setSpacing(14);

    gameTitleLabel = new QLabel("5x5 TIC-TAC-TOE", leftCard);
    gameTitleLabel->setObjectName("GameTitle");
    gameTitleLabel->setWordWrap(true);

    gameSubtitleLabel = new QLabel("Play 24 moves • Count 3-in-a-row triplets", leftCard);
    gameSubtitleLabel->setObjectName("GameSubtitle");
    gameSubtitleLabel->setWordWrap(true);

    auto* turnBox = new QFrame(leftCard);
    turnBox->setObjectName("TurnBanner");
    auto* turnLayout = new QHBoxLayout(turnBox);
    turnLayout->setContentsMargins(14, 12, 14, 12);
    turnLayout->setSpacing(10);

    auto* turnDot = new QLabel("●", turnBox);
    turnDot->setObjectName("TurnDot");
    turnDot->setFixedWidth(16);

    turnStatusLabel = new QLabel("Current Turn:\nPlayer 1", turnBox);
    turnStatusLabel->setObjectName("TurnText");
    turnStatusLabel->setWordWrap(true);

    turnLayout->addWidget(turnDot, 0, Qt::AlignTop);
    turnLayout->addWidget(turnStatusLabel, 1);

    auto* modesBox = new QFrame(leftCard);
    modesBox->setObjectName("StatsBox");
    auto* modesLayout = new QVBoxLayout(modesBox);
    modesLayout->setContentsMargins(14, 12, 14, 12);
    modesLayout->setSpacing(10);

    auto* p1Header = new QLabel("PLAYER 1 SETTINGS", modesBox);
    p1Header->setObjectName("StatRowHighlight");
    modesLayout->addWidget(p1Header);

    auto* p1Row = new QHBoxLayout();
    p1Row->setSpacing(6);
    p1NameEdit = new QLineEdit("Player 1", modesBox);
    p1NameEdit->setPlaceholderText("Player 1 name...");
    p1TypeCombo = new QComboBox(modesBox);
    p1TypeCombo->addItem("Human", static_cast<int>(bgf::PlayerType::HUMAN));
    p1TypeCombo->addItem("Random Bot", static_cast<int>(bgf::PlayerType::RANDOM));
    p1TypeCombo->addItem("Smart AI", static_cast<int>(bgf::PlayerType::AI));
    p1Row->addWidget(p1NameEdit, 1);
    p1Row->addWidget(p1TypeCombo, 1);
    modesLayout->addLayout(p1Row);

    auto* p2Header = new QLabel("PLAYER 2 SETTINGS", modesBox);
    p2Header->setObjectName("StatRowHighlight");
    modesLayout->addWidget(p2Header);

    auto* p2Row = new QHBoxLayout();
    p2Row->setSpacing(6);
    p2NameEdit = new QLineEdit("Player 2", modesBox);
    p2NameEdit->setPlaceholderText("Player 2 name...");
    p2TypeCombo = new QComboBox(modesBox);
    p2TypeCombo->addItem("Human", static_cast<int>(bgf::PlayerType::HUMAN));
    p2TypeCombo->addItem("Random Bot", static_cast<int>(bgf::PlayerType::RANDOM));
    p2TypeCombo->addItem("Smart AI", static_cast<int>(bgf::PlayerType::AI));
    p2TypeCombo->setCurrentIndex(2);
    p2Row->addWidget(p2NameEdit, 1);
    p2Row->addWidget(p2TypeCombo, 1);
    modesLayout->addLayout(p2Row);

    connect(p1TypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onPlayerModeChanged);
    connect(p2TypeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::onPlayerModeChanged);
    connect(p1NameEdit, &QLineEdit::editingFinished, this, &MainWindow::onPlayerModeChanged);
    connect(p2NameEdit, &QLineEdit::editingFinished, this, &MainWindow::onPlayerModeChanged);

    auto* statsBox = new QFrame(leftCard);
    statsBox->setObjectName("StatsBox");
    auto* statsLayout = new QVBoxLayout(statsBox);
    statsLayout->setContentsMargins(14, 12, 14, 12);
    statsLayout->setSpacing(8);

    statsLine1Label = new QLabel("", statsBox);
    statsLine1Label->setObjectName("StatRow");
    statsLine1Label->setWordWrap(true);

    statsLine2Label = new QLabel("", statsBox);
    statsLine2Label->setObjectName("StatRow");
    statsLine2Label->setWordWrap(true);

    statsLine3Label = new QLabel("", statsBox);
    statsLine3Label->setObjectName("StatRowHighlight");
    statsLine3Label->setWordWrap(true);

    statsLayout->addWidget(statsLine1Label);
    statsLayout->addWidget(statsLine2Label);
    statsLayout->addWidget(statsLine3Label);

    rulesBodyLabel = new QLabel("", leftCard);
    rulesBodyLabel->setObjectName("RulesText");
    rulesBodyLabel->setWordWrap(true);

    startGameBtn = new QPushButton("START THE GAME", leftCard);
    startGameBtn->setObjectName("StartGameBtn");
    startGameBtn->setCursor(Qt::PointingHandCursor);
    connect(startGameBtn, &QPushButton::clicked, this, &MainWindow::onStartGameClicked);

    leftLayout->addWidget(gameTitleLabel);
    leftLayout->addWidget(gameSubtitleLabel);
    leftLayout->addWidget(turnBox);
    leftLayout->addWidget(modesBox);
    leftLayout->addWidget(startGameBtn);
    leftLayout->addWidget(statsBox);
    leftLayout->addWidget(rulesBodyLabel);
    leftLayout->addStretch();

    mainColumnsLayout->addWidget(leftCard);

    // ---------- العمود الأوسط: شبكة اللعب ----------
    auto* centerCard = new QFrame(arenaPage);
    centerCard->setObjectName("PanelCard");
    auto* centerLayout = new QVBoxLayout(centerCard);
    centerLayout->setContentsMargins(24, 24, 24, 20);
    centerLayout->setSpacing(14);

    boardContainer = new QWidget(centerCard);
    boardGridLayout = new QGridLayout(boardContainer);
    boardGridLayout->setSpacing(14);
    boardGridLayout->setContentsMargins(0, 0, 0, 0);

    centerLayout->addWidget(boardContainer, 1, Qt::AlignCenter);

    auxBarContainer = new QWidget(centerCard);
    auxBarGrid = new QGridLayout(auxBarContainer);
    auxBarGrid->setContentsMargins(0, 0, 0, 0);
    auxBarGrid->setSpacing(6);
    auxButtonGroup = new QButtonGroup(this);
    auxBarContainer->hide();

    centerLayout->addWidget(auxBarContainer, 0, Qt::AlignCenter);

    mainColumnsLayout->addWidget(centerCard, 1);

    // ---------- العمود الأيمن ----------
    auto* rightCard = new QFrame(arenaPage);
    rightCard->setObjectName("PanelCard");
    rightCard->setFixedWidth(310);
    auto* rightLayout = new QVBoxLayout(rightCard);
    rightLayout->setContentsMargins(22, 22, 22, 22);
    rightLayout->setSpacing(14);

    auto* historyHeader = new QLabel("MATCH HISTORY", rightCard);
    historyHeader->setObjectName("SectionHeader");

    historyHiddenHintLabel = new QLabel("🔒 Hidden during Memory match.\nAll moves will be revealed once the match finishes!", rightCard);
    historyHiddenHintLabel->setObjectName("RulesText");
    historyHiddenHintLabel->setAlignment(Qt::AlignCenter);
    historyHiddenHintLabel->setWordWrap(true);
    historyHiddenHintLabel->hide();

    historyList = new QListWidget(rightCard);
    historyList->setObjectName("HistoryList");
    historyList->setSelectionMode(QAbstractItemView::NoSelection);

    restartBtn = new QPushButton("RESTART GAME", rightCard);
    restartBtn->setObjectName("RestartBtn");
    restartBtn->setCursor(Qt::PointingHandCursor);
    connect(restartBtn, &QPushButton::clicked, this, &MainWindow::onRestartClicked);

    mainMenuBtn = new QPushButton("MAIN MENU", rightCard);
    mainMenuBtn->setObjectName("MainMenuBtn");
    mainMenuBtn->setCursor(Qt::PointingHandCursor);
    connect(mainMenuBtn, &QPushButton::clicked, this, &MainWindow::toggleMainMenuDrawer);

    rightLayout->addWidget(historyHeader);
    rightLayout->addWidget(historyHiddenHintLabel);
    rightLayout->addWidget(historyList, 1);
    rightLayout->addWidget(restartBtn);
    rightLayout->addWidget(mainMenuBtn);

    mainColumnsLayout->addWidget(rightCard);

    centralStack->addWidget(startScreenPage);
    centralStack->addWidget(arenaPage);

    setupVictoryOverlayAndAudio();
}
void MainWindow::applyPaletteStyleSheet() {
    setStyleSheet(R"(
        QWidget#CentralRoot {
            background-color: #0D3B66;
            font-family: 'Segoe UI', Arial, sans-serif;
        }
        QWidget#TopDrawer {
            background-color: #0D3B66;
            border: 2px solid #1FA7A6;
            border-radius: 16px;
        }
        QLabel#BrandTitle {
            color: #FFC857;
            font-size: 15px;
            font-weight: 800;
            padding-right: 6px;
        }
        QPushButton#GameTabBtn {
            background-color: #6C2E7B;
            color: #FFD8C7;
            border: 2px solid #8B7FD6;
            border-radius: 12px;
            font-size: 10px;
            font-weight: 700;
            padding: 4px;
        }
        QPushButton#GameTabBtn:hover {
            border-color: #FFC857;
        }
        QPushButton#GameTabBtn:checked {
            background-color: #FF8A5B;
            color: #0D3B66;
            border: 2px solid #FFC857;
        }
        QFrame#PanelCard {
            background-color: #0D3B66;
            border: 2px solid #1FA7A6;
            border-radius: 20px;
        }
        QLabel#GameTitle, QLabel#SectionHeader {
            color: #FFC857;
            font-size: 20px;
            font-weight: 800;
            letter-spacing: 0.5px;
        }
        QLabel#GameSubtitle {
            color: #FFD8C7;
            font-size: 12px;
        }
        QFrame#TurnBanner {
            background-color: #6C2E7B;
            border: 1px solid #8B7FD6;
            border-radius: 12px;
        }
        QLabel#TurnDot {
            color: #E75480;
            font-size: 14px;
        }
        QLabel#TurnText {
            color: #FF8A5B;
            font-size: 14px;
            font-weight: 700;
        }
        QFrame#StatsBox {
            background-color: #0D3B66;
            border: 1px solid #1FA7A6;
            border-radius: 12px;
        }
        QLabel#StatKey, QLabel#StatRow {
            color: #FFD8C7;
            font-size: 12px;
            font-weight: 600;
        }
        QLabel#StatRowHighlight {
            color: #1FA7A6;
            font-size: 12px;
            font-weight: 800;
        }
        QLabel#RulesText {
            color: #FFD8C7;
            font-size: 12px;
            line-height: 1.45;
        }
        QLineEdit {
            background-color: #6C2E7B;
            color: #FFD8C7;
            border: 1px solid #8B7FD6;
            border-radius: 8px;
            padding: 5px 8px;
            font-weight: 600;
        }
        QLineEdit:focus {
            border-color: #FFC857;
        }
        QComboBox {
            background-color: #6C2E7B;
            color: #FFD8C7;
            border: 1px solid #8B7FD6;
            border-radius: 8px;
            padding: 5px 8px;
            font-weight: 600;
        }
        QComboBox QAbstractItemView {
            background-color: #6C2E7B;
            color: #FFD8C7;
            selection-background-color: #FF8A5B;
            selection-color: #0D3B66;
        }
        QPushButton#AuxTokenBtn {
            background-color: #6C2E7B;
            color: #FFD8C7;
            border: 2px solid #8B7FD6;
            border-radius: 8px;
            font-size: 13px;
            font-weight: 800;
            padding: 2px;
        }
        QPushButton#AuxTokenBtn:hover {
            border-color: #FFC857;
        }
        QPushButton#AuxTokenBtn:checked {
            background-color: #FF8A5B;
            color: #0D3B66;
            border-color: #FFC857;
        }
        QPushButton#AuxTokenBtn:disabled {
            background-color: #0D3B66;
            color: #6C2E7B;
            border-color: #6C2E7B;
        }
        QListWidget#HistoryList {
            background-color: #0D3B66;
            border: none;
            outline: none;
        }
        QPushButton#StartGameBtn {
            background-color: #FFC857;
            color: #0D3B66;
            border: none;
            border-radius: 12px;
            padding: 11px 14px;
            font-size: 13px;
            font-weight: 800;
        }
        QPushButton#StartGameBtn:hover {
            background-color: #FFD8C7;
        }
        QPushButton#StartGameBtn:disabled {
            background-color: #1FA7A6;
            color: #0D3B66;
        }
        QListWidget#HistoryList::item {
            background-color: #6C2E7B;
            color: #FFD8C7;
            border: 1px solid #8B7FD6;
            border-radius: 10px;
            padding: 9px 12px;
            margin-bottom: 7px;
            font-size: 12px;
            font-weight: 600;
        }
        QPushButton#RestartBtn {
            background-color: #FF8A5B;
            color: #0D3B66;
            border: none;
            border-radius: 12px;
            padding: 12px 14px;
            font-size: 13px;
            font-weight: 800;
        }
        QPushButton#RestartBtn:hover {
            background-color: #FFC857;
        }
        QPushButton#MainMenuBtn {
            background-color: #1FA7A6;
            color: #0D3B66;
            border: none;
            border-radius: 12px;
            padding: 12px 14px;
            font-size: 13px;
            font-weight: 800;
        }
        QPushButton#MainMenuBtn:hover {
            background-color: #FFD8C7;
        }
       QLabel#CinemaTitle {
            color: #FFC857;
            font-size: 28px;
            font-weight: 900;
            letter-spacing: 1.5px;
        }
        QLabel#CinemaSubtitle {
            color: #FFD8C7;
            font-size: 14px;
            font-weight: 600;
            letter-spacing: 0.4px;
        }
        QPushButton#StartGameCardBtn {
            background-color: qlineargradient(
                x1:0, y1:0, x2:1, y2:1,
                stop:0 #6C2E7B,
                stop:0.55 #4A1E63,
                stop:1 #0D3B66
            );
            color: #FFD8C7;
            border: 2px solid #8B7FD6;
            border-radius: 18px;
            font-size: 18px;
            font-weight: 800;
            padding: 18px 22px;
            text-align: left;
        }
        QPushButton#StartGameCardBtn:hover {
            background-color: qlineargradient(
                x1:0, y1:0, x2:1, y2:1,
                stop:0 #FF8A5B,
                stop:1 #FFC857
            );
            color: #0D3B66;
            border: 2px solid #FFC857;
        }
        QPushButton#StartGameCardBtn:pressed {
            background-color: #FFC857;
            color: #0D3B66;
            border: 2px solid #FFD8C7;
        }
    )");
}

QString MainWindow::resolvedPlayerName(int playerIndex) const {
    if (playerIndex == 0) {
        QString n = p1NameEdit ? p1NameEdit->text().trimmed() : "";
        if (!n.isEmpty()) return n;
        auto t = static_cast<bgf::PlayerType>(p1TypeCombo->currentData().toInt());
        return (t == bgf::PlayerType::AI) ? "Smart AI 1" : (t == bgf::PlayerType::RANDOM ? "Random Bot 1" : "Player 1");
    }
    else {
        QString n = p2NameEdit ? p2NameEdit->text().trimmed() : "";
        if (!n.isEmpty()) return n;
        auto t = static_cast<bgf::PlayerType>(p2TypeCombo->currentData().toInt());
        return (t == bgf::PlayerType::AI) ? "Smart AI" : (t == bgf::PlayerType::RANDOM ? "Random Bot" : "Player 2");
    }
}

void MainWindow::updateHistoryVisibility() {
    bool hideForMemory = (currentGameId == GameId::MEMORY && !isGameOver());
    if (historyList) historyList->setVisible(!hideForMemory);
    if (historyHiddenHintLabel) historyHiddenHintLabel->setVisible(hideForMemory);
}

void MainWindow::toggleMainMenuDrawer() {
    playButtonClickSound();
    drawerAnim->stop();
    if (!isDrawerOpen) {
        drawerAnim->setStartValue(topDrawer->maximumHeight());
        drawerAnim->setEndValue(98);
        isDrawerOpen = true;
    }
    else {
        drawerAnim->setStartValue(topDrawer->maximumHeight());
        drawerAnim->setEndValue(0);
        isDrawerOpen = false;
    }
    drawerAnim->start();
}

void MainWindow::onGameSelected(int index) {
    if (index < 0 || index >= static_cast<int>(gamesCatalog.size())) return;

    const auto& meta = gamesCatalog[index];
    if (!meta.isImplemented) {
        QMessageBox::information(this, meta.fullTitle,
            "This game is queued for integration once its Board class is added.");
        gameSelectorButtons[static_cast<int>(currentGameId)]->setChecked(true);
        return;
    }

    if (isDrawerOpen) {
        toggleMainMenuDrawer();
    }
    startGame(meta.id);
}

void MainWindow::onRestartClicked() {
    playButtonClickSound();
    hideVictoryOverlay();
    startGame(currentGameId);
}

void MainWindow::onPlayerModeChanged() {
    startGame(currentGameId);
}

void MainWindow::startGame(GameId id) {
    hasSelectedOrigin = false;
    selectedFromRow = -1;
    selectedFromCol = -1;
    hideVictoryOverlay();
    currentGameId = id;
    moveCounter = 0;
    historyList->clear();

    for (int i = 0; i < static_cast<int>(gameSelectorButtons.size()); ++i) {
        gameSelectorButtons[i]->setChecked(i == static_cast<int>(id));
    }

    const auto& meta = gamesCatalog[static_cast<int>(id)];
    gameTitleLabel->setText(meta.fullTitle);
    gameSubtitleLabel->setText(meta.subtitle);
    rulesBodyLabel->setText(meta.rulesText);

    auto p1Type = static_cast<bgf::PlayerType>(p1TypeCombo->currentData().toInt());
    auto p2Type = static_cast<bgf::PlayerType>(p2TypeCombo->currentData().toInt());
    if (!meta.supportsSmartAI) {
        if (p1Type == bgf::PlayerType::AI) p1Type = bgf::PlayerType::RANDOM;
        if (p2Type == bgf::PlayerType::AI) p2Type = bgf::PlayerType::RANDOM;
    }

    std::string p1Name = resolvedPlayerName(0).toStdString();
    std::string p2Name = resolvedPlayerName(1).toStdString();

    charEngine.reset();
    charBoard.reset();
    intEngine.reset();
    intBoard.reset();

    if (id == GameId::NUMERICAL) {
        intBoard = std::make_shared<NumericalBoard>();
        auto makeIntPlayer = [&](const std::string& name, int sym, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<int>> {
            if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<int>>(name, sym);
            return std::make_shared<bgf::Player<int>>(name, sym, bgf::PlayerType::HUMAN);
            };
        std::array<std::shared_ptr<bgf::Player<int>>, 2> players = {
            makeIntPlayer(p1Name, 1, p1Type),
            makeIntPlayer(p2Name, 2, p2Type)
        };
        intEngine = std::make_unique<bgf::GameEngine<int>>(intBoard, players);
        buildGrid(intBoard->get_rows(), intBoard->get_columns());
    }
    else {
        auto makeCharPlayer = [&](const std::string& name, char sym, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
            if (t == bgf::PlayerType::RANDOM) {
                return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
            }
            if (t == bgf::PlayerType::AI) {
                if (id == GameId::FIVE_BY_FIVE) return std::make_shared<FiveByFiveSmartAI>(name, sym);
                if (id == GameId::WORD)         return std::make_shared<WordSmartAI>(name, sym);
                if (id == GameId::DIAMOND)      return std::make_shared<DiamondSmartPlayer>(name, sym);
                if (id == GameId::MISERE)       return std::make_shared<MisereMinimaxPlayer>(name, sym);
                if (id == GameId::GAME_11_INFINITY)   return std::make_shared<InfinitySmartAI>(name, sym);
                if (id == GameId::SUS)          return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
                if (id == GameId::FOUR_BY_FOUR)    return std::make_shared<FourByFourSmartAI>(name, sym);
                if (id == GameId::GAME_10_PYRAMID) return std::make_shared<PyramidSmartAI>(name, sym);
            }
            return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
            };

        char s1 = (id == GameId::SUS) ? 'S' : (id == GameId::WORD ? '1' : 'X');
        char s2 = (id == GameId::SUS) ? 'U' : (id == GameId::WORD ? '2' : 'O');

        if (id == GameId::MEMORY)             charBoard = std::make_shared<MemoryBoard>();
        else if (id == GameId::SUS)           charBoard = std::make_shared<SUSBoard>();
        else if (id == GameId::FOUR_IN_A_ROW) charBoard = std::make_shared<FourInARowBoard>();
        else if (id == GameId::MISERE)        charBoard = std::make_shared<MisereBoard>();
        else if (id == GameId::GAME_11_INFINITY) charBoard = std::make_shared<InfinityBoard>();
        else if (id == GameId::FIVE_BY_FIVE)  charBoard = std::make_shared<FiveByFiveBoard>();
        else if (id == GameId::WORD)          charBoard = std::make_shared<WordBoard>();
        else if (id == GameId::DIAMOND)       charBoard = std::make_shared<DiamondBoard>();
        else if (id == GameId::FOUR_BY_FOUR)    charBoard = std::make_shared<FourByFourBoard>();
        else if (id == GameId::GAME_10_PYRAMID) charBoard = std::make_shared<PyramidBoard>();

        std::array<std::shared_ptr<bgf::Player<char>>, 2> players = {
            makeCharPlayer(p1Name, s1, p1Type),
            makeCharPlayer(p2Name, s2, p2Type)
        };
        charEngine = std::make_unique<bgf::GameEngine<char>>(charBoard, players);
        buildGrid(charBoard->get_rows(), charBoard->get_columns());
    }

    buildAuxInputBar();
    updateHistoryVisibility();
    refreshBoardUI();
    updateTurnAndStatsUI();
    matchStarted = false;
    if (startGameBtn) {
        startGameBtn->setEnabled(true);
        startGameBtn->setText("START THE GAME");
    }
    updateTurnAndStatsUI();
}
void MainWindow::onStartGameClicked() {
    playButtonClickSound();
    if (matchStarted) return;
    matchStarted = true;
    if (startGameBtn) {
        startGameBtn->setEnabled(false);
        startGameBtn->setText("MATCH IN PROGRESS");
    }
    updateTurnAndStatsUI();
    triggerAiTurnIfNeeded();
}
void MainWindow::buildGrid(int rows, int cols) {
    QLayoutItem* item = nullptr;
    while ((item = boardGridLayout->takeAt(0)) != nullptr) {
        if (item->widget()) delete item->widget();
        delete item;
    }
    cellWidgets.clear();
    cellWidgets.resize(rows, std::vector<GameCellWidget*>(cols, nullptr));

    int tileSize = (rows >= 6 || cols >= 7) ? 72 : (rows == 5 ? 86 : 120);

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            auto* cell = new GameCellWidget(r, c, boardContainer);
            cell->setFixedSize(tileSize, tileSize);

            if (currentGameId == GameId::DIAMOND && (std::abs(r - 2) + std::abs(c - 2) > 2)) {
                cell->setVisible(false);
            }
            if (currentGameId == GameId::GAME_10_PYRAMID) {
                bool validPyCell = (r == 0 && c == 2) ||
                    (r == 1 && c >= 1 && c <= 3) ||
                    (r == 2 && c >= 0 && c <= 4);
                cell->setVisible(validPyCell);
            }

            connect(cell, &GameCellWidget::clicked, this, &MainWindow::onBoardCellClicked);

            cellWidgets[r][c] = cell;
            boardGridLayout->addWidget(cell, r, c);
        }
    }
}

void MainWindow::buildAuxInputBar() {
    QLayoutItem* item = nullptr;
    while ((item = auxBarGrid->takeAt(0)) != nullptr) {
        if (item->widget()) delete item->widget();
        delete item;
    }
    for (auto* b : auxButtonGroup->buttons()) {
        auxButtonGroup->removeButton(b);
    }

    if (currentGameId == GameId::NUMERICAL) {
        auxBarContainer->show();
        selectedNumber = 1;
        for (int n = 1; n <= 9; ++n) {
            auto* btn = new QPushButton(QString::number(n), auxBarContainer);
            btn->setObjectName("AuxTokenBtn");
            btn->setCheckable(true);
            btn->setFixedSize(44, 38);
            if (n == 1) btn->setChecked(true);
            auxButtonGroup->addButton(btn, n);
            auxBarGrid->addWidget(btn, 0, n - 1);
            connect(btn, &QPushButton::clicked, this, [this, n]() {
                selectedNumber = n;
                });
        }
    }
    else if (currentGameId == GameId::WORD) {
        // ترتيب الحروف A-Z في صفّين منظمين (13 حرف في كل صف) بمسافات واضحة
        auxBarContainer->show();
        selectedLetter = 'A';
        for (int idx = 0; idx < 26; ++idx) {
            char ch = static_cast<char>('A' + idx);
            auto* btn = new QPushButton(QString(QChar(ch)), auxBarContainer);
            btn->setObjectName("AuxTokenBtn");
            btn->setCheckable(true);
            btn->setFixedSize(36, 34);
            if (ch == 'A') btn->setChecked(true);
            auxButtonGroup->addButton(btn, ch);

            int row = idx / 13;
            int col = idx % 13;
            auxBarGrid->addWidget(btn, row, col);

            connect(btn, &QPushButton::clicked, this, [this, ch]() {
                selectedLetter = ch;
                });
        }
    }
    else {
        auxBarContainer->hide();
    }
}

void MainWindow::onBoardCellClicked(int row, int col) {
    if (!matchStarted || isGameOver()) return;
    if (isGameOver()) return;

    if (isNumericalMode()) {
        if (intEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;

        QString actorName = QString::fromStdString(intEngine->get_current_player().get_name());
        bgf::Move<int> move(row, col, selectedNumber);
        if (intEngine->submit_move(move)) {
            ++moveCounter;
            appendHistory(QString("Turn %1: %2 placed %3 at (%4, %5)")
                .arg(moveCounter).arg(actorName).arg(selectedNumber).arg(row).arg(col));
            refreshBoardUI();
            updateTurnAndStatsUI();
            triggerAiTurnIfNeeded();
        }
    }
    else {
        if (charEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN) return;

        char sym = (currentGameId == GameId::WORD)
            ? selectedLetter
            : charEngine->get_current_player().get_symbol();

        QString actorName = QString::fromStdString(charEngine->get_current_player().get_name());
        if (currentGameId == GameId::FOUR_BY_FOUR) {
            char curSym = charEngine->get_current_player().get_symbol();
            char cellSym = charBoard->get_cell(row, col);

            if (!hasSelectedOrigin) {
                if (cellSym == curSym) {
                    hasSelectedOrigin = true;
                    selectedFromRow = row;
                    selectedFromCol = col;
                    turnStatusLabel->setText(QString("Selected (%1, %2)\nNow pick empty neighbor").arg(row).arg(col));
                }
                return;
            }

            if (cellSym == curSym) {
                selectedFromRow = row;
                selectedFromCol = col;
                turnStatusLabel->setText(QString("Selected (%1, %2)\nNow pick empty neighbor").arg(row).arg(col));
                return;
            }

            bgf::Move<char> move(row, col, curSym, selectedFromRow, selectedFromCol);
            hasSelectedOrigin = false;
            if (charEngine->submit_move(move)) {
                ++moveCounter;
                appendHistory(QString("Turn %1: %2 moved (%3,%4) → (%5,%6)")
                    .arg(moveCounter).arg(actorName).arg(selectedFromRow).arg(selectedFromCol).arg(row).arg(col));
                refreshBoardUI();
                updateTurnAndStatsUI();
                triggerAiTurnIfNeeded();
            }
            return;
        }
        bgf::Move<char> move(row, col, sym);

        if (currentGameId == GameId::FOUR_BY_FOUR) {
    char curSym = charEngine->get_current_player().get_symbol();
    char cellSym = charBoard->get_cell(row, col);

    if (!hasSelectedOrigin) {
        if (cellSym == curSym) {
            hasSelectedOrigin = true;
            selectedFromRow = row;
            selectedFromCol = col;
            turnStatusLabel->setText(QString("Selected (%1, %2)\nNow pick empty neighbor").arg(row).arg(col));
        }
        return;
    }

    if (cellSym == curSym) {
        selectedFromRow = row;
        selectedFromCol = col;
        turnStatusLabel->setText(QString("Selected (%1, %2)\nNow pick empty neighbor").arg(row).arg(col));
        return;
    }

    bgf::Move<char> move(row, col, curSym, selectedFromRow, selectedFromCol);
    hasSelectedOrigin = false;
    if (charEngine->submit_move(move)) {
        ++moveCounter;
        appendHistory(QString("Turn %1: %2 moved (%3,%4) → (%5,%6)")
            .arg(moveCounter).arg(actorName).arg(selectedFromRow).arg(selectedFromCol).arg(row).arg(col));
        refreshBoardUI();
        updateTurnAndStatsUI();
        triggerAiTurnIfNeeded();
    }
    return;
}

        if (charEngine->submit_move(move)) {
            ++moveCounter;
            appendHistory(QString("Turn %1: %2 played (%3, %4) → %5")
                .arg(moveCounter).arg(actorName).arg(row).arg(col).arg(QChar(sym)));
            refreshBoardUI();
            updateTurnAndStatsUI();
            triggerAiTurnIfNeeded();
        }
    }

}

void MainWindow::triggerAiTurnIfNeeded() {
    if (!matchStarted || isGameOver()) return;
    if (isGameOver()) return;

    bool isAiTurn = isNumericalMode()
        ? (intEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN)
        : (charEngine->get_current_player().get_type() != bgf::PlayerType::HUMAN);

    if (!isAiTurn) return;

    QTimer::singleShot(220, this, [this]() {
        if (isGameOver()) return;

        if (isNumericalMode()) {
            QString botName = QString::fromStdString(intEngine->get_current_player().get_name());
            if (intEngine->step_ai()) {
                ++moveCounter;
                appendHistory(QString("Turn %1: %2 played a number").arg(moveCounter).arg(botName));
            }
        }
        else {
            QString botName = QString::fromStdString(charEngine->get_current_player().get_name());
            if (charEngine->step_ai()) {
                ++moveCounter;
                appendHistory(QString("Turn %1: %2 made a move").arg(moveCounter).arg(botName));
            }
        }

        refreshBoardUI();
        updateTurnAndStatsUI();
        triggerAiTurnIfNeeded();
        });
}

void MainWindow::refreshBoardUI() {
    if (isNumericalMode()) {
        const auto& mat = intBoard->get_display_matrix();
        for (int r = 0; r < intBoard->get_rows(); ++r) {
            for (int c = 0; c < intBoard->get_columns(); ++c) {
                int val = mat[r][c];
                GameCellWidget* cell = cellWidgets[r][c];
                if (val == 0) {
                    cell->setCellContent("", "");
                }
                else {
                    cell->setCellContent(QString::number(val), (val % 2 == 1) ? "NUM_ODD" : "NUM_EVEN");
                }
            }
        }

        auto* numBoard = dynamic_cast<NumericalBoard*>(intBoard.get());
        if (numBoard) {
            bool oddTurn = numBoard->is_odd_turn();
            for (int n = 1; n <= 9; ++n) {
                auto* btn = qobject_cast<QPushButton*>(auxButtonGroup->button(n));
                if (!btn) continue;
                bool valid = !numBoard->is_number_used(n) && ((n % 2 == 1) == oddTurn);
                btn->setEnabled(valid);
                if (valid && !auxButtonGroup->checkedButton()->isEnabled()) {
                    btn->setChecked(true);
                    selectedNumber = n;
                }
            }
        }
    }
    else {
        // عند انتهاء مباراة Memory نكشف الرموز الحقيقية (get_board_matrix) ليرى اللاعبون سبب الفوز
        const auto& mat = (currentGameId == GameId::MEMORY && isGameOver())
            ? charBoard->get_board_matrix()
            : charBoard->get_display_matrix();

        for (int r = 0; r < charBoard->get_rows(); ++r) {
            for (int c = 0; c < charBoard->get_columns(); ++c) {
                char ch = mat[r][c];
                GameCellWidget* cell = cellWidgets[r][c];
                if (ch == ' ' || ch == '.') {
                    cell->setCellContent("", "");
                }
                else if (currentGameId != GameId::WORD && (ch == 'X' || ch == 'S')) {
                    cell->setCellContent(QString(QChar(ch)), "X");
                }
                else if (currentGameId != GameId::WORD && (ch == 'O' || ch == 'U')) {
                    cell->setCellContent(QString(QChar(ch)), "O");
                }
                else {
                    cell->setCellContent(QString(QChar(ch)), "TEXT");
                }
            }
        }
    }
}

void MainWindow::updateTurnAndStatsUI() {
    updateHistoryVisibility();

    if (isGameOver()) {
        turnStatusLabel->setText("MATCH FINISHED:\n" + currentStatusMessage());
        // عند نهاية الجولة كشف رموز لوحة Memory
        if (currentGameId == GameId::MEMORY) {
            refreshBoardUI();
        }
    }
    else if (!matchStarted) {
        turnStatusLabel->setText("READY TO START:\nClick 'START THE GAME'");
    }
    else {
        QString curName = isNumericalMode()
            ? QString::fromStdString(intEngine->get_current_player().get_name())
            : QString::fromStdString(charEngine->get_current_player().get_name());
        turnStatusLabel->setText("Current Turn:\n" + curName);
    }

    if (currentGameId == GameId::FIVE_BY_FIVE) {
        auto* fb = dynamic_cast<FiveByFiveBoard*>(charBoard.get());
        if (fb) {
            statsLine1Label->show();
            statsLine2Label->show();
            statsLine1Label->setText(QString("%1 (X) TRIPLETS:    %2").arg(resolvedPlayerName(0)).arg(fb->count_three_in_a_row('X')));
            statsLine2Label->setText(QString("%1 (O) TRIPLETS:    %2").arg(resolvedPlayerName(1)).arg(fb->count_three_in_a_row('O')));
            statsLine3Label->setText(QString("MOVES PLAYED:             %1 / 24").arg(fb->get_n_moves()));
        }
    }
    else if (isNumericalMode()) {
        statsLine1Label->show();
        statsLine2Label->show();
        statsLine1Label->setText(QString("%1: ODD (1,3,5,7,9)").arg(resolvedPlayerName(0)));
        statsLine2Label->setText(QString("%1: EVEN (2,4,6,8)").arg(resolvedPlayerName(1)));
        statsLine3Label->setText(QString("MOVES PLAYED:                 %1 / 9").arg(intBoard->get_n_moves()));
    }
    else {
        statsLine1Label->hide();
        statsLine2Label->hide();
        int maxCells = charBoard->get_rows() * charBoard->get_columns();
        statsLine3Label->setText(QString("MOVES PLAYED:             %1 / %2").arg(charBoard->get_n_moves()).arg(maxCells));
    }

    checkGameOverCelebration();
}

void MainWindow::appendHistory(const QString& entry) {
    historyList->addItem(entry);
    historyList->scrollToBottom();
}

bool MainWindow::isGameOver() const {
    if (isNumericalMode()) return intEngine && intEngine->get_status() != bgf::GameStatus::IN_PROGRESS;
    return charEngine && charEngine->get_status() != bgf::GameStatus::IN_PROGRESS;
}

QString MainWindow::currentStatusMessage() const {
    if (isNumericalMode()) return QString::fromStdString(intEngine->get_status_message());
    return QString::fromStdString(charEngine->get_status_message());
}

// ==================== رسالة الفوز + قصاصات الورق الملونة + موسيقى التهنئة ====================
void MainWindow::setupVictoryOverlayAndAudio() {
    confettiTimer = new QTimer(this);
    confettiTimer->setInterval(16);
    connect(confettiTimer, &QTimer::timeout, this, &MainWindow::updateConfettiFrame);

    if (centralWidget()) {
        centralWidget()->installEventFilter(this);
    }

    victoryOverlay = new QFrame(centralWidget());
    victoryOverlay->setObjectName("VictoryOverlayCard");
    victoryOverlay->setFixedSize(460, 270);
    victoryOverlay->hide();

    auto* vLayout = new QVBoxLayout(victoryOverlay);
    vLayout->setContentsMargins(26, 22, 26, 22);
    vLayout->setSpacing(10);

    victoryTitleLabel = new QLabel("MATCH FINISHED!", victoryOverlay);
    victoryTitleLabel->setObjectName("VictoryTitle");
    victoryTitleLabel->setAlignment(Qt::AlignCenter);
    victoryTitleLabel->setWordWrap(true);

    victorySubLabel = new QLabel("", victoryOverlay);
    victorySubLabel->setObjectName("VictorySub");
    victorySubLabel->setAlignment(Qt::AlignCenter);
    victorySubLabel->setWordWrap(true);

    victoryReasonLabel = new QLabel("", victoryOverlay);
    victoryReasonLabel->setObjectName("VictoryReason");
    victoryReasonLabel->setAlignment(Qt::AlignCenter);
    victoryReasonLabel->setWordWrap(true);

    auto* btnRow = new QHBoxLayout();
    btnRow->setSpacing(12);

    viewBoardOverlayBtn = new QPushButton("VIEW BOARD & HISTORY", victoryOverlay);
    viewBoardOverlayBtn->setObjectName("MainMenuBtn");
    viewBoardOverlayBtn->setCursor(Qt::PointingHandCursor);
    connect(viewBoardOverlayBtn, &QPushButton::clicked, this, [this]() {
        playButtonClickSound();
        if (victoryOverlay) victoryOverlay->hide();
        });

    playAgainOverlayBtn = new QPushButton("PLAY AGAIN", victoryOverlay);
    playAgainOverlayBtn->setObjectName("RestartBtn");
    playAgainOverlayBtn->setCursor(Qt::PointingHandCursor);
    connect(playAgainOverlayBtn, &QPushButton::clicked, this, [this]() {
        playButtonClickSound();
        hideVictoryOverlay();
        startGame(currentGameId);
        });

    btnRow->addWidget(viewBoardOverlayBtn);
    btnRow->addWidget(playAgainOverlayBtn);

    vLayout->addWidget(victoryTitleLabel);
    vLayout->addWidget(victorySubLabel);
    vLayout->addWidget(victoryReasonLabel);
    vLayout->addStretch();
    vLayout->addLayout(btnRow);

    victoryOverlay->setStyleSheet(R"(
        QFrame#VictoryOverlayCard {
            background-color: #0D3B66;
            border: 3px solid #FFC857;
            border-radius: 22px;
        }
        QLabel#VictoryTitle {
            color: #FFC857;
            font-size: 25px;
            font-weight: 900;
        }
        QLabel#VictorySub {
            color: #FFD8C7;
            font-size: 15px;
            font-weight: 800;
        }
        QLabel#VictoryReason {
            color: #1FA7A6;
            font-size: 12px;
            font-weight: 700;
        }
    )");
}
void MainWindow::playButtonClickSound() {
    if (!soundEnabled) return;

    const int sampleRate = 22050;
    const int channels = 1;
    const int bitsPerSample = 16;
    const double durationSec = 0.045;
    int totalSamples = static_cast<int>(sampleRate * durationSec);

    QByteArray pcmData;
    pcmData.resize(totalSamples * static_cast<int>(sizeof(qint16)));
    auto* samples = reinterpret_cast<qint16*>(pcmData.data());

    const double twoPi = 6.28318530717958647692;
    for (int i = 0; i < totalSamples; ++i) {
        double t = static_cast<double>(i) / sampleRate;
        double progress = static_cast<double>(i) / qMax(1, totalSamples);
        double env = (1.0 - progress) * qMin(1.0, progress / 0.1);
        double freq = 880.0 + 320.0 * progress;
        double sampleVal = std::sin(twoPi * freq * t) * env * 0.22;
        qint16 s = static_cast<qint16>(qBound(-32767.0, sampleVal * 32767.0, 32767.0));
        samples[i] = qToLittleEndian<qint16>(s);
    }

    const quint32 byteRate = sampleRate * channels * (bitsPerSample / 8);
    const quint16 blockAlign = channels * (bitsPerSample / 8);
    const quint32 dataSize = static_cast<quint32>(pcmData.size());
    const quint32 chunkSize = 36 + dataSize;

    QByteArray wav;
    wav.reserve(44 + static_cast<int>(dataSize));
    wav.append("RIFF", 4);

    auto appendU32LE = [&wav](quint32 v) {
        char buf[4];
        qToLittleEndian<quint32>(v, buf);
        wav.append(buf, 4);
        };
    auto appendU16LE = [&wav](quint16 v) {
        char buf[2];
        qToLittleEndian<quint16>(v, buf);
        wav.append(buf, 2);
        };

    appendU32LE(chunkSize);
    wav.append("WAVEfmt ", 8);
    appendU32LE(16);
    appendU16LE(1);
    appendU16LE(channels);
    appendU32LE(sampleRate);
    appendU32LE(byteRate);
    appendU16LE(blockAlign);
    appendU16LE(bitsPerSample);
    wav.append("data", 4);
    appendU32LE(dataSize);
    wav.append(pcmData);

    const QString clickPath = QDir::tempPath() + "/fcai_ui_click.wav";
    QFile f(clickPath);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        f.write(wav);
        f.close();
        PlaySoundA(clickPath.toLocal8Bit().constData(), NULL, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
    }
}

void MainWindow::playVictoryFanfareSynthesized() {
    const int sampleRate = 22050;
    const int channels = 1;
    const int bitsPerSample = 16;

    struct Note { double freq; double duration; };
    const std::vector<Note> melody = {
        { 523.25, 0.13 },
        { 659.25, 0.13 },
        { 783.99, 0.13 },
        { 1046.50, 0.28 },
        { 783.99, 0.11 },
        { 1046.50, 0.45 }
    };

    double totalSec = 0.0;
    for (const auto& n : melody) totalSec += n.duration;
    int totalSamples = static_cast<int>(totalSec * sampleRate);

    QByteArray pcmData;
    pcmData.resize(totalSamples * sizeof(qint16));
    auto* samples = reinterpret_cast<qint16*>(pcmData.data());

    const double twoPi = 6.28318530717958647692;
    int idx = 0;

    for (const auto& note : melody) {
        int noteSamples = static_cast<int>(note.duration * sampleRate);
        for (int i = 0; i < noteSamples && idx < totalSamples; ++i, ++idx) {
            double t = static_cast<double>(i) / sampleRate;
            double progress = static_cast<double>(i) / qMax(1, noteSamples);

            double attack = qMin(1.0, progress / 0.08);
            double release = qMin(1.0, (1.0 - progress) / 0.22);
            double env = attack * release;

            double wave = 0.72 * std::sin(twoPi * note.freq * t)
                + 0.28 * std::sin(twoPi * (note.freq * 2.0) * t);

            double amp = wave * env * 0.45;
            qint16 s = static_cast<qint16>(qBound(-32767.0, amp * 32767.0, 32767.0));
            samples[idx] = qToLittleEndian<qint16>(s);
        }
    }

    const quint32 byteRate = sampleRate * channels * (bitsPerSample / 8);
    const quint16 blockAlign = channels * (bitsPerSample / 8);
    const quint32 dataSize = static_cast<quint32>(pcmData.size());
    const quint32 chunkSize = 36 + dataSize;

    QByteArray wav;
    wav.reserve(44 + static_cast<int>(dataSize));
    wav.append("RIFF", 4);

    auto appendU32LE = [&wav](quint32 v) {
        char buf[4];
        qToLittleEndian<quint32>(v, buf);
        wav.append(buf, 4);
        };
    auto appendU16LE = [&wav](quint16 v) {
        char buf[2];
        qToLittleEndian<quint16>(v, buf);
        wav.append(buf, 2);
        };

    appendU32LE(chunkSize);
    wav.append("WAVEfmt ", 8);
    appendU32LE(16);
    appendU16LE(1);
    appendU16LE(channels);
    appendU32LE(sampleRate);
    appendU32LE(byteRate);
    appendU16LE(blockAlign);
    appendU16LE(bitsPerSample);
    wav.append("data", 4);
    appendU32LE(dataSize);
    wav.append(pcmData);

    const QString wavPath = QDir::tempPath() + "/fcai_victory_fanfare.wav";
    QFile f(wavPath);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        f.write(wav);
        f.close();

        if (soundEnabled) {
            PlaySoundA(wavPath.toLocal8Bit().constData(), NULL, SND_FILENAME | SND_ASYNC);
        }
    }
}

void MainWindow::spawnConfettiBurst() {
    confettiPieces.clear();
    const std::vector<QColor> palette = {
        QColor("#E75480"),
        QColor("#FFC857"),
        QColor("#1FA7A6"),
        QColor("#FF8A5B"),
        QColor("#8B7FD6"),
        QColor("#FFD8C7")
    };

    int w = qMax(400, centralWidget()->width());
    std::uniform_real_distribution<qreal> xDist(20.0, w - 20.0);
    std::uniform_real_distribution<qreal> yDist(-240.0, -10.0);
    std::uniform_real_distribution<qreal> vxDist(-1.4, 1.4);
    std::uniform_real_distribution<qreal> vyDist(2.4, 5.6);
    std::uniform_real_distribution<qreal> angDist(0.0, 360.0);
    std::uniform_real_distribution<qreal> vAngDist(-7.5, 7.5);
    std::uniform_int_distribution<int> cDist(0, static_cast<int>(palette.size()) - 1);

    for (int i = 0; i < 95; ++i) {
        ConfettiPiece cp;
        cp.x = xDist(rng);
        cp.y = yDist(rng);
        cp.vx = vxDist(rng);
        cp.vy = vyDist(rng);
        cp.angle = angDist(rng);
        cp.vAngle = vAngDist(rng);
        cp.w = (i % 2 == 0) ? 10.0 : 7.0;
        cp.h = (i % 3 == 0) ? 6.0 : 4.5;
        cp.color = palette[cDist(rng)];
        confettiPieces.push_back(cp);
    }

    showConfettiCanvas = true;
    confettiTimer->start();
}

void MainWindow::updateConfettiFrame() {
    int h = qMax(300, centralWidget()->height());
    int w = qMax(400, centralWidget()->width());
    bool anyActive = false;

    for (auto& cp : confettiPieces) {
        cp.x += cp.vx + std::sin(cp.y * 0.03) * 0.6;
        cp.y += cp.vy;
        cp.angle += cp.vAngle;

        if (cp.y < h + 30 && cp.x > -30 && cp.x < w + 30) {
            anyActive = true;
        }
    }

    if (centralWidget()) {
        centralWidget()->update();
    }

    if (!anyActive) {
        confettiTimer->stop();
        showConfettiCanvas = false;
        confettiPieces.clear();
    }
}

void MainWindow::drawVictoryOverlay(QPainter& p) {
    if (!showConfettiCanvas || confettiPieces.empty()) return;

    p.save();
    p.setRenderHint(QPainter::Antialiasing, true);
    for (const auto& cp : confettiPieces) {
        p.save();
        p.translate(cp.x, cp.y);
        p.rotate(cp.angle);
        p.setPen(Qt::NoPen);
        p.setBrush(cp.color);
        p.drawRoundedRect(QRectF(-cp.w / 2.0, -cp.h / 2.0, cp.w, cp.h), 1.5, 1.5);
        p.restore();
    }
    p.restore();
}

bool MainWindow::eventFilter(QObject* watched, QEvent* event) {
    if (watched == centralWidget() && event->type() == QEvent::Paint) {
        bool res = QMainWindow::eventFilter(watched, event);
        if (showConfettiCanvas) {
            QPainter p(centralWidget());
            drawVictoryOverlay(p);
        }
        return res;
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::checkGameOverCelebration() {
    if (!isGameOver()) {
        celebrationShownForCurrentMatch = false;
        return;
    }
    if (celebrationShownForCurrentMatch) return;
    celebrationShownForCurrentMatch = true;

    QString statusMsg = currentStatusMessage();
    victoryTitleLabel->setText("MATCH FINISHED!");
    victorySubLabel->setText(statusMsg.isEmpty() ? "We have a winner!" : statusMsg);

    QString reasonText = "Click 'VIEW BOARD & HISTORY' to inspect the winning line and move log.";
    if (currentGameId == GameId::MISERE) {
        reasonText = "Misère Rule: Completing 3-in-a-row of your own mark causes you to lose! Click 'VIEW BOARD & HISTORY' to inspect.";
    }
    else if (currentGameId == GameId::FIVE_BY_FIVE) {
        auto* fb = dynamic_cast<FiveByFiveBoard*>(charBoard.get());
        if (fb) {
            reasonText = QString("Final Triplets — %1 (X): %2  |  %3 (O): %4.\nClick 'VIEW BOARD & HISTORY' to inspect.")
                .arg(resolvedPlayerName(0)).arg(fb->count_three_in_a_row('X'))
                .arg(resolvedPlayerName(1)).arg(fb->count_three_in_a_row('O'));
        }
    }
    else if (currentGameId == GameId::MEMORY) {
        reasonText = "All hidden marks ('?') and Match History are now revealed! Click 'VIEW BOARD & HISTORY' to inspect.";
    }
    victoryReasonLabel->setText(reasonText);

    if (centralWidget() && victoryOverlay) {
        int x = (centralWidget()->width() - victoryOverlay->width()) / 2;
        int y = (centralWidget()->height() - victoryOverlay->height()) / 2;
        victoryOverlay->move(qMax(10, x), qMax(10, y));
        victoryOverlay->show();
        victoryOverlay->raise();
    }

    spawnConfettiBurst();
    playVictoryFanfareSynthesized();
}

void MainWindow::hideVictoryOverlay() {
    if (victoryOverlay) {
        victoryOverlay->hide();
    }
    if (confettiTimer) {
        confettiTimer->stop();
    }
    showConfettiCanvas = false;
    confettiPieces.clear();
    celebrationShownForCurrentMatch = false;
    if (centralWidget()) {
        centralWidget()->update();
    }

}