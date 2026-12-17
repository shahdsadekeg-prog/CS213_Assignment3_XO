#pragma once

#include <QMainWindow>
#include <QWidget>
#include <QPushButton>
#include <QLabel>
#include <QListWidget>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QComboBox>
#include <QLineEdit>
#include <QPropertyAnimation>
#include <QButtonGroup>
#include <QPaintEvent>
#include <QMouseEvent>
#include <QIcon>
#include <QTimer>
#include <QFrame>
#include <QEvent>
#include <QPainter>
#include <QStackedWidget>
#include <QScrollArea>
#include <memory>
#include <vector>
#include <string>
#include <random>

#include "BoardGame_Framework.h"
#include "Diamond_Game.h"
#include "FiveByFive_Game.h"
#include "FourInARow_Game.h"
#include "Memory_Game.h"
#include "Misere_Game.h"
#include "Numerical_Game.h"
#include "SUS_Game.h"
#include "Word_Game.h"
#include "Infinity_Game.h"
#include "FourByFourGame.h"
#include "PyramidGame.h"

enum class GameId {
    NUMERICAL = 0,
    MEMORY,
    SUS,
    FOUR_IN_A_ROW,
    MISERE,
    FIVE_BY_FIVE,
    WORD,
    DIAMOND,
    FOUR_BY_FOUR,
    GAME_10_PYRAMID,
    GAME_11_INFINITY
};

// خانة مرسومة بـ QPainter لرسم X و O والأرقام والحروف بشكل حاد وواضح
class GameCellWidget : public QWidget {
    Q_OBJECT

public:
    explicit GameCellWidget(int r, int c, QWidget* parent = nullptr);

    void setCellContent(const QString& text, const QString& kind);
    void setHovered(bool h);
    int row() const { return m_row; }
    int col() const { return m_col; }

signals:
    void clicked(int row, int col);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    int m_row;
    int m_col;
    QString m_text;
    QString m_kind; // "X", "O", "NUM_ODD", "NUM_EVEN", "TEXT", ""
    bool m_hovered = false;
};

struct GameMetadata {
    GameId id;
    QString shortName;
    QString fullTitle;
    QString subtitle;
    QString rulesText;
    bool isImplemented;
    bool supportsSmartAI;
};

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget* parent = nullptr);
    ~MainWindow() override = default;

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;


private slots:
    void toggleMainMenuDrawer();
    void onGameSelected(int index);
    void onBoardCellClicked(int row, int col);
    void onRestartClicked();
    void onPlayerModeChanged();
    void updateConfettiFrame();
    void onStartGameClicked();
    void refreshPlayerTypeCombos(bool allowSmartAi);


private:
    struct ConfettiPiece {
        qreal x = 0.0;
        qreal y = 0.0;
        qreal vx = 0.0;
        qreal vy = 0.0;
        qreal angle = 0.0;
        qreal vAngle = 0.0;
        qreal w = 8.0;
        qreal h = 5.0;
        QColor color;

    };

    void setupUi();
    void applyPaletteStyleSheet();
    void initGamesCatalog();
    QIcon buildGameIcon(GameId id) const;

    void startGame(GameId id);
    void buildGrid(int rows, int cols);
    void buildAuxInputBar();
    void refreshBoardUI();
    void updateTurnAndStatsUI();
    void triggerAiTurnIfNeeded();
    void appendHistory(const QString& entry);
    void updateHistoryVisibility();

    // رسالة الفوز + قصاصات الورق الملونة + موسيقى التهنئة المولّدة بالكود
    void setupVictoryOverlayAndAudio();
    void checkGameOverCelebration();
    void hideVictoryOverlay();
    void spawnConfettiBurst();
    void playVictoryFanfareSynthesized();
    void drawVictoryOverlay(QPainter& p);
    void playButtonClickSound();

    bool isNumericalMode() const { return currentGameId == GameId::NUMERICAL; }
    bool isGameOver() const;
    QString currentStatusMessage() const;
    QString resolvedPlayerName(int playerIndex) const;

    std::vector<GameMetadata> gamesCatalog;
    GameId currentGameId = GameId::FIVE_BY_FIVE;

    std::unique_ptr<bgf::GameEngine<char>> charEngine;
    std::shared_ptr<bgf::Board<char>> charBoard;

    std::unique_ptr<bgf::GameEngine<int>> intEngine;
    std::shared_ptr<bgf::Board<int>> intBoard;

    QWidget* topDrawer = nullptr;
    QPropertyAnimation* drawerAnim = nullptr;
    bool isDrawerOpen = false;
    std::vector<QPushButton*> gameSelectorButtons;

    QLabel* gameTitleLabel = nullptr;
    QLabel* gameSubtitleLabel = nullptr;
    QLabel* turnStatusLabel = nullptr;
    QLabel* statsLine1Label = nullptr;
    QLabel* statsLine2Label = nullptr;
    QLabel* statsLine3Label = nullptr;
    QLabel* rulesBodyLabel = nullptr;

    QLineEdit* p1NameEdit = nullptr;
    QLineEdit* p2NameEdit = nullptr;
    QComboBox* p1TypeCombo = nullptr;
    QComboBox* p2TypeCombo = nullptr;

    QWidget* boardContainer = nullptr;
    QGridLayout* boardGridLayout = nullptr;
    std::vector<std::vector<GameCellWidget*>> cellWidgets;

    QStackedWidget* centralStack = nullptr;
    QWidget* startScreenPage = nullptr;
    QWidget* arenaPage = nullptr;
    bool hasSelectedGameYet = false;

    QWidget* auxBarContainer = nullptr;
    QGridLayout* auxBarGrid = nullptr;
    QButtonGroup* auxButtonGroup = nullptr;
    int selectedNumber = 1;
    char selectedLetter = 'A';

    QListWidget* historyList = nullptr;
    QLabel* historyHiddenHintLabel = nullptr;
    QPushButton* restartBtn = nullptr;
    QPushButton* mainMenuBtn = nullptr;
    int moveCounter = 0;

    // عناصر الفوز والاحتفال
    QFrame* victoryOverlay = nullptr;
    QLabel* victoryTitleLabel = nullptr;
    QLabel* victorySubLabel = nullptr;
    QLabel* victoryReasonLabel = nullptr;
    QPushButton* viewBoardOverlayBtn = nullptr;
    QPushButton* playAgainOverlayBtn = nullptr;
    QPushButton* startGameBtn = nullptr;

    QTimer* confettiTimer = nullptr;
    std::vector<ConfettiPiece> confettiPieces;
    bool celebrationShownForCurrentMatch = false;
    bool showConfettiCanvas = false;
    bool soundEnabled = true;
    bool matchStarted = false;
    bool hasSelectedOrigin = false;
    int selectedFromRow = -1;
    int selectedFromCol = -1;
    std::mt19937 rng{ std::random_device{}() };
};