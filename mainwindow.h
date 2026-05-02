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
    BubbleBullet(BulletType type = Normal, QGraphicsItem *parent = nullptr);
    void updatePosition();
private:
    int speed;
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
    void checkCollisions();
    void gameOver();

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
    QList<ButterflyEnemy*> enemies;
    QList<BubbleBullet*> bullets;
    QList<BubbleBullet*> redBullets;
    QList<BubbleBullet*> enemyBullets;
    QList<GoldItem*> goldItems;
    enum Difficulty { Easy, Normal, Hard };
    Difficulty difficulty;
    int score;
    bool gameRunning;
    bool gameStarted;
    bool difficultySelected;
    int keys[4]; // 0: up, 1: down, 2: left, 3: right
    bool qKeyPressed;
    bool lastWasType1; // 记录上一次生成的敌机类型
    QGraphicsTextItem *titleText;
    QGraphicsTextItem *difficultyText;
    QGraphicsTextItem *scoreText;
    QGraphicsTextItem *highScoreText;
    int highScore;
    void loadHighScore();
    void saveHighScore();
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
private:
    int speed;
    int health;
    int maxHealth;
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