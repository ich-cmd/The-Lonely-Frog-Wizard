#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsPixmapItem>
#include <QGraphicsItem>
#include <QTimer>
#include <QKeyEvent>
#include <QList>
#include <QSet>
#include <QSettings>

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class FrogPlane;
class ButterflyEnemy;

class BubbleBullet : public QGraphicsPixmapItem
{
public:
    enum BulletType { Normal, Red, Enemy };
    BubbleBullet(BulletType type = Normal, int damage = 1, QGraphicsItem *parent = nullptr);
    void updatePosition();
    int getDamage() const { return damage; }
private:
    int speed;
    int damage;
    BulletType bulletType;
};

class GoldItem : public QGraphicsPixmapItem
{
public:
    GoldItem(QGraphicsItem *parent = nullptr);
    void updatePosition();
private:
    int speed;
};

class EnergyItem : public QGraphicsPixmapItem
{
public:
    EnergyItem(QGraphicsItem *parent = nullptr);
    void updatePosition();
private:
    int speed;
};



class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;

private slots:
    void gameLoop();
    void spawnEnemy();
    void shootBullet();
    void shootRedBullet();
    void enemyShootBullet();
    void spawnGold();
    void spawnEnergy();
    void checkCollisions();
    void updateShieldUI();
    void gameOver();
    void restartGame();
    void returnToStartScreen();
    int calculateStars(int score);
    QString getComment(int stars);
    void updateScoreAnimation();

private:
    Ui::MainWindow *ui;
    QGraphicsScene *scene;
    QGraphicsView *view;
    FrogPlane *player;
    QTimer *gameTimer;
    QTimer *enemyTimer;
    QTimer *bulletTimer;
    QTimer *enemyBulletTimer;
    QTimer *goldTimer;
    QTimer *energyTimer;
    QTimer *survivalTimer;
    QList<ButterflyEnemy*> enemies;
    QList<BubbleBullet*> bullets;
    QList<BubbleBullet*> redBullets;
    QList<BubbleBullet*> enemyBullets;
    QList<GoldItem*> goldItems;
    QList<EnergyItem*> energyItems;
    enum Difficulty { Easy, Normal, Hard };
    Difficulty difficulty;
    int score;
    int killCount;
    int goldCount;
    int comboCount;
    int maxComboCount;
    bool gameRunning;
    bool gameStarted;
    bool difficultySelected;
    int keys[4]; // 0: up, 1: down, 2: left, 3: right
    bool qKeyPressed;
    bool lastWasType1; // 记录上一次生成的敌机类型
    QGraphicsTextItem *titleText;
    QGraphicsTextItem *difficultyText;
    QGraphicsTextItem *scoreText;
    QGraphicsTextItem *healthText;
    QGraphicsTextItem *highScoreText;
    QList<QGraphicsPixmapItem*> shieldIcons;
    QGraphicsPixmapItem *playerShieldEffect;
    QGraphicsPixmapItem *achievementButton;
    QGraphicsTextItem *scoreDisplayText;
    QTimer *scoreAnimationTimer;
    int animatedScore;
    QGraphicsScene *achievementScene;
    QGraphicsView *achievementView;
    QList<QGraphicsTextItem*> achievementTexts;
    int highScore;
    void loadHighScore();
    void saveHighScore();
    
    // 成就系统
    struct Achievement {
        QString name;
        int target;
        bool unlocked;
    };
    
    Achievement killAchievements[3];
    Achievement goldAchievements[3];
    Achievement timeAchievements[3];
    
    int totalKills;
    int totalGold;
    int longestSurvivalTime;
    int currentSurvivalTime;
    
    void initAchievements();
    void checkAchievements();
    void saveAchievements();
    void loadAchievements();
    QString showAchievement(Achievement &ach, const QString &type);
    void showAchievementUI();
    void closeAchievementUI();
    bool eventFilter(QObject *obj, QEvent *event);
    
    // 新手引导系统
    bool isFirstTimePlaying();
    void showTutorial();
    void nextTutorialStep();
    void closeTutorial();
    void startTutorialGame();
    void endTutorialGame();
    QGraphicsScene *tutorialScene;
    QGraphicsView *tutorialView;
    QList<QGraphicsTextItem*> tutorialTexts;
    QList<QGraphicsItem*> tutorialItems;
    int tutorialStep;
    bool tutorialActive;
    bool tutorialPracticeMode;
    
    // 暂停功能
    bool gamePaused;
    QGraphicsPixmapItem *pauseButton;
    QGraphicsPixmapItem *continueButton;
    QGraphicsRectItem *pauseOverlay;
    void togglePause();
    void showPauseMenu();
    void hidePauseMenu();
};

class FrogPlane : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    FrogPlane(QGraphicsItem *parent = nullptr);
    void moveUp();
    void moveDown();
    void moveLeft();
    void moveRight();
    void takeDamage(int damage);
    void heal(int amount);
    void resetHealth();
    bool isAlive() const { return health > 0; }
    int getHealth() const { return health; }
    int getMaxHealth() const { return maxHealth; }
    bool isPoweredUp() const { return poweredUp; }
    void setPoweredUp(bool powered);
    bool isShielded() const { return shielded; }
    void setShielded(bool shield);
    int getShieldCount() const { return shieldCount; }
    void addShield(int count = 1);
    void setShieldCount(int count);
    bool activateShield();
private:
    int speed;
    int health;
    int maxHealth;
    bool poweredUp;
    bool shielded;
    int shieldCount;
    QGraphicsRectItem *healthBar;
};

class ButterflyEnemy : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT
public:
    ButterflyEnemy(bool isType1, int difficulty = 1, QGraphicsItem *parent = nullptr);
    void updatePosition();
    bool isType1() const { return type1; }
    bool canShoot() const { return type1 && shootDelay <= 0; }
    int getHealth() const { return health; }
    void takeDamage(int damage);
    bool isAlive() const { return health > 0; }
private:
    int speed;
    bool type1;
    int shootDelay;
    int health;
    int maxHealth;
    QGraphicsRectItem *healthBar;
};

#endif // MAINWINDOW_H