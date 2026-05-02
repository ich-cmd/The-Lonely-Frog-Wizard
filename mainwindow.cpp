#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QGraphicsRectItem>
#include <QRandomGenerator>
#include <QMessageBox>
#include <QFile>
#include <QDataStream>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setFixedSize(800, 600);
    setWindowTitle("孤独的蛙法师");

    scene = new QGraphicsScene(this);
    scene->setSceneRect(0, 0, 800, 600);

    view = new QGraphicsView(scene, this);
    view->setGeometry(0, 0, 800, 600);
    view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setBackgroundBrush(QBrush(QImage("background.png").scaled(800, 600)));

    player = new FrogPlane();
    player->setPos(400 - player->pixmap().width()/2, 500);

    score = 0;
    highScore = 0;
    loadHighScore();
    gameRunning = false;
    gameStarted = false;
    difficultySelected = false;
    difficulty = Normal;
    for (int i = 0; i < 4; i++) keys[i] = 0;
    qKeyPressed = false;
    lastWasType1 = false;

    titleText = new QGraphicsTextItem();
    titleText->setPlainText("孤独的蛙法师");
    QFont font("STKaiti", 48, QFont::Bold, true);
    font.setItalic(true);
    titleText->setFont(font);
    titleText->setDefaultTextColor(Qt::black);
    titleText->setPos(800/2 - titleText->boundingRect().width()/2, 150);
    scene->addItem(titleText);

    difficultyText = new QGraphicsTextItem();
    difficultyText->setPlainText("选择难度：\n1 - 简单\n2 - 中等\n3 - 困难");
    QFont diffFont("STKaiti", 28, QFont::Bold, true);
    diffFont.setItalic(true);
    difficultyText->setFont(diffFont);
    difficultyText->setDefaultTextColor(Qt::black);
    difficultyText->setPos(800/2 - difficultyText->boundingRect().width()/2, 300);
    scene->addItem(difficultyText);

    gameTimer = new QTimer(this);
    connect(gameTimer, &QTimer::timeout, this, &MainWindow::gameLoop);
    gameTimer->start(16);

    enemyTimer = new QTimer(this);
    connect(enemyTimer, &QTimer::timeout, this, &MainWindow::spawnEnemy);

    bulletTimer = new QTimer(this);
    connect(bulletTimer, &QTimer::timeout, this, &MainWindow::shootBullet);

    enemyBulletTimer = new QTimer(this);
    connect(enemyBulletTimer, &QTimer::timeout, this, &MainWindow::enemyShootBullet);

    goldTimer = new QTimer(this);
    connect(goldTimer, &QTimer::timeout, this, &MainWindow::spawnGold);
}

MainWindow::~MainWindow()
{
    delete ui;
    delete scene;
    delete view;
    delete player;
}

void MainWindow::keyPressEvent(QKeyEvent *event)
{
    if (!difficultySelected) {
        switch(event->key()) {
        case Qt::Key_1:
            difficulty = Easy;
            break;
        case Qt::Key_2:
            difficulty = Normal;
            break;
        case Qt::Key_3:
            difficulty = Hard;
            break;
        default:
            return;
        }
        
        difficultySelected = true;
        gameStarted = true;
        gameRunning = true;
        score = 0;
        
        scene->removeItem(titleText);
        delete titleText;
        scene->removeItem(difficultyText);
        delete difficultyText;
        
        scene->addItem(player);
        
        scoreText = new QGraphicsTextItem();
        scoreText->setPlainText("得分: 0");
        QFont scoreFont("STKaiti", 20, QFont::Bold);
        scoreText->setFont(scoreFont);
        scoreText->setDefaultTextColor(Qt::black);
        scoreText->setPos(10, 10);
        scene->addItem(scoreText);
        
        enemyTimer->start(1500);
        bulletTimer->start(300);
        enemyBulletTimer->start(3000);
        goldTimer->start(4000);
        
        return;
    }
    
    switch(event->key()) {
    case Qt::Key_Up:
    case Qt::Key_W:
        keys[0] = 1;
        break;
    case Qt::Key_Down:
    case Qt::Key_S:
        keys[1] = 1;
        break;
    case Qt::Key_Left:
    case Qt::Key_A:
        keys[2] = 1;
        break;
    case Qt::Key_Right:
    case Qt::Key_D:
        keys[3] = 1;
        break;
    case Qt::Key_Q:
        qKeyPressed = true;
        break;
    }
}

void MainWindow::keyReleaseEvent(QKeyEvent *event)
{
    switch(event->key()) {
    case Qt::Key_Up:
    case Qt::Key_W:
        keys[0] = 0;
        break;
    case Qt::Key_Down:
    case Qt::Key_S:
        keys[1] = 0;
        break;
    case Qt::Key_Left:
    case Qt::Key_A:
        keys[2] = 0;
        break;
    case Qt::Key_Right:
    case Qt::Key_D:
        keys[3] = 0;
        break;
    case Qt::Key_Q:
        qKeyPressed = false;
        break;
    }
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    if (!difficultySelected) {
        QPoint clickPos = event->pos();
        
        if (clickPos.y() > 300 && clickPos.y() < 450) {
            if (clickPos.x() > 350 && clickPos.x() < 450) {
                int difficultyRegion = (clickPos.y() - 300) / 50;
                switch(difficultyRegion) {
                case 0: // 简单区域
                    difficulty = Easy;
                    break;
                case 1: // 中等区域
                    difficulty = Normal;
                    break;
                case 2: // 困难区域
                    difficulty = Hard;
                    break;
                default:
                    return;
                }
                
                difficultySelected = true;
                gameStarted = true;
                gameRunning = true;
                score = 0;
                
                scene->removeItem(titleText);
                delete titleText;
                scene->removeItem(difficultyText);
                delete difficultyText;
                
                scene->addItem(player);
                
                scoreText = new QGraphicsTextItem();
                scoreText->setPlainText("得分: 0");
                QFont scoreFont("STKaiti", 20, QFont::Bold);
                scoreText->setFont(scoreFont);
                scoreText->setDefaultTextColor(Qt::black);
                scoreText->setPos(10, 10);
                scene->addItem(scoreText);
                
                highScoreText = new QGraphicsTextItem();
                highScoreText->setPlainText("最高分: " + QString::number(highScore));
                highScoreText->setFont(scoreFont);
                highScoreText->setDefaultTextColor(Qt::black);
                highScoreText->setPos(800 - highScoreText->boundingRect().width() - 10, 10);
                scene->addItem(highScoreText);
                
                enemyTimer->start(1500);
                bulletTimer->start(300);
                enemyBulletTimer->start(3000);
                goldTimer->start(4000);
            }
        }
    }
}

void MainWindow::gameLoop()
{
    if (!gameRunning) return;

    if (!player) return;
    
    if (keys[0]) player->moveUp();
    if (keys[1]) player->moveDown();
    if (keys[2]) player->moveLeft();
    if (keys[3]) player->moveRight();

    if (qKeyPressed) {
        shootRedBullet();
        qKeyPressed = false;
    }

    QList<ButterflyEnemy*> enemiesCopy = enemies;
    for (ButterflyEnemy *enemy : enemiesCopy) {
        if (enemy) {
            enemy->updatePosition();
        }
    }
    
    QList<BubbleBullet*> bulletsCopy = bullets;
    for (BubbleBullet *bullet : bulletsCopy) {
        if (bullet) {
            bullet->updatePosition();
        }
    }
    
    QList<BubbleBullet*> redBulletsCopy = redBullets;
    for (BubbleBullet *bullet : redBulletsCopy) {
        if (bullet) {
            bullet->updatePosition();
        }
    }
    
    QList<BubbleBullet*> enemyBulletsCopy = enemyBullets;
    for (BubbleBullet *bullet : enemyBulletsCopy) {
        if (bullet) {
            bullet->updatePosition();
        }
    }
    
    QList<GoldItem*> goldItemsCopy = goldItems;
    for (GoldItem *gold : goldItemsCopy) {
        if (gold) {
            gold->updatePosition();
        }
    }
    
    checkCollisions();
}

void MainWindow::spawnEnemy()
{
    if (!gameRunning) return;

    bool spawnType1 = !lastWasType1;

    ButterflyEnemy *enemy = new ButterflyEnemy(spawnType1, difficulty);
    lastWasType1 = spawnType1;

    int x = QRandomGenerator::global()->bounded(800 - enemy->pixmap().width());
    enemy->setPos(x, -enemy->pixmap().height());
    scene->addItem(enemy);
    enemies.append(enemy);
}

void MainWindow::shootBullet()
{
    if (!gameRunning) return;

    BubbleBullet *bullet = new BubbleBullet(BubbleBullet::Normal);
    QPointF playerPos = player->pos();
    bullet->setPos(playerPos.x() + player->pixmap().width()/2 - bullet->pixmap().width()/2,
                   playerPos.y() - bullet->pixmap().height());
    scene->addItem(bullet);
    bullets.append(bullet);
}

void MainWindow::shootRedBullet()
{
    if (!gameRunning) return;

    QPointF playerPos = player->pos();
    
    for (int i = -1; i <= 1; i++) {
        BubbleBullet *bullet = new BubbleBullet(BubbleBullet::Red);
        bullet->setPos(playerPos.x() + player->pixmap().width()/2 - bullet->pixmap().width()/2 + i * 30,
                       playerPos.y() - bullet->pixmap().height());
        scene->addItem(bullet);
        redBullets.append(bullet);
    }
}

void MainWindow::enemyShootBullet()
{
    if (!gameRunning) return;

    for (ButterflyEnemy *enemy : enemies) {
        if (enemy->canShoot()) {
            BubbleBullet *bullet = new BubbleBullet(BubbleBullet::Enemy);
            QPointF enemyPos = enemy->pos();
            bullet->setPos(enemyPos.x() + enemy->pixmap().width()/2 - bullet->pixmap().width()/2,
                           enemyPos.y() + enemy->pixmap().height());
            scene->addItem(bullet);
            enemyBullets.append(bullet);
        }
    }
}

void MainWindow::spawnGold()
{
    if (!gameRunning) return;

    GoldItem *gold = new GoldItem();
    int x = QRandomGenerator::global()->bounded(800 - gold->pixmap().width());
    gold->setPos(x, -gold->pixmap().height());
    scene->addItem(gold);
    goldItems.append(gold);
}

void MainWindow::checkCollisions()
{
    if (!player || !gameRunning) return;
    
    QList<ButterflyEnemy*> enemiesToRemove;
    QList<BubbleBullet*> bulletsToRemove;
    QList<BubbleBullet*> redBulletsHit;
    QList<BubbleBullet*> enemyBulletsToRemove;
    QList<GoldItem*> goldItemsToRemove;

    QList<ButterflyEnemy*> enemiesCopy = enemies;
    for (ButterflyEnemy *enemy : enemiesCopy) {
        if (!enemy) continue;
        
        if (enemy->pos().y() > 600) {
            gameOver();
            return;
        }

        if (player->collidesWithItem(enemy)) {
            player->takeDamage(1);
            if (!player->isAlive()) {
                gameOver();
                return;
            }
            if (!enemiesToRemove.contains(enemy)) {
                enemiesToRemove.append(enemy);
            }
        }

        QList<BubbleBullet*> bulletsCopy = bullets;
        for (BubbleBullet *bullet : bulletsCopy) {
            if (!bullet) continue;
            if (!enemy->isType1() && enemy->collidesWithItem(bullet)) {
                if (!bulletsToRemove.contains(bullet)) {
                    bulletsToRemove.append(bullet);
                }
                enemy->takeDamage(1);
                if (!enemy->isAlive() && !enemiesToRemove.contains(enemy)) {
                    enemiesToRemove.append(enemy);
                    score += 100;
                }
            }
        }

        QList<BubbleBullet*> redBulletsCopy = redBullets;
        for (BubbleBullet *bullet : redBulletsCopy) {
            if (!bullet) continue;
            if (enemy->isType1() && enemy->collidesWithItem(bullet)) {
                if (!redBulletsHit.contains(bullet)) {
                    redBulletsHit.append(bullet);
                }
                if (!enemiesToRemove.contains(enemy)) {
                    enemiesToRemove.append(enemy);
                    score += 100;
                }
                break;
            }
        }
    }

    QList<BubbleBullet*> bulletsCopy = bullets;
    for (BubbleBullet *bullet : bulletsCopy) {
        if (!bullet) continue;
        if (bullet->pos().y() < -bullet->pixmap().height()) {
            if (!bulletsToRemove.contains(bullet)) {
                bulletsToRemove.append(bullet);
            }
        }
    }

    QList<BubbleBullet*> redBulletsToRemove;
    QList<BubbleBullet*> redBulletsCopy = redBullets;
    for (BubbleBullet *bullet : redBulletsCopy) {
        if (!bullet) continue;
        if (bullet->pos().y() < -bullet->pixmap().height()) {
            if (!redBulletsToRemove.contains(bullet)) {
                redBulletsToRemove.append(bullet);
            }
        }
    }

    for (BubbleBullet *bullet : redBulletsHit) {
        if (!bullet) continue;
        if (!redBulletsToRemove.contains(bullet)) {
            redBulletsToRemove.append(bullet);
        }
    }

    for (BubbleBullet *bullet : redBulletsToRemove) {
        if (bullet && scene->items().contains(bullet)) {
            scene->removeItem(bullet);
        }
        if (bullet && redBullets.contains(bullet)) {
            redBullets.removeOne(bullet);
        }
        if (bullet) {
            delete bullet;
        }
    }

    QList<BubbleBullet*> enemyBulletsCopy = enemyBullets;
    for (BubbleBullet *bullet : enemyBulletsCopy) {
        if (!bullet) continue;
        if (bullet->pos().y() > 600) {
            if (!enemyBulletsToRemove.contains(bullet)) {
                enemyBulletsToRemove.append(bullet);
            }
        } else if (player->collidesWithItem(bullet)) {
            player->takeDamage(1);
            if (!player->isAlive()) {
                gameOver();
                return;
            }
            if (!enemyBulletsToRemove.contains(bullet)) {
                enemyBulletsToRemove.append(bullet);
            }
        }
    }

    for (ButterflyEnemy *enemy : enemiesToRemove) {
        if (enemy && scene->items().contains(enemy)) {
            scene->removeItem(enemy);
        }
        if (enemy && enemies.contains(enemy)) {
            enemies.removeOne(enemy);
        }
        if (enemy) {
            delete enemy;
        }
    }

    for (BubbleBullet *bullet : bulletsToRemove) {
        if (bullet && scene->items().contains(bullet)) {
            scene->removeItem(bullet);
        }
        if (bullet && bullets.contains(bullet)) {
            bullets.removeOne(bullet);
        }
        if (bullet) {
            delete bullet;
        }
    }

    for (BubbleBullet *bullet : enemyBulletsToRemove) {
        if (bullet && scene->items().contains(bullet)) {
            scene->removeItem(bullet);
        }
        if (bullet && enemyBullets.contains(bullet)) {
            enemyBullets.removeOne(bullet);
        }
        if (bullet) {
            delete bullet;
        }
    }

    QList<GoldItem*> goldItemsCopy = goldItems;
    for (GoldItem *gold : goldItemsCopy) {
        if (!gold) continue;
        if (gold->pos().y() > 600) {
            if (!goldItemsToRemove.contains(gold)) {
                goldItemsToRemove.append(gold);
            }
        } else if (player->collidesWithItem(gold)) {
            player->heal(1);
            if (!goldItemsToRemove.contains(gold)) {
                goldItemsToRemove.append(gold);
            }
        }
    }

    for (GoldItem *gold : goldItemsToRemove) {
        if (gold && scene->items().contains(gold)) {
            scene->removeItem(gold);
        }
        if (gold && goldItems.contains(gold)) {
            goldItems.removeOne(gold);
        }
        if (gold) {
            delete gold;
        }
    }
    
    if (scoreText) {
        scoreText->setPlainText("得分: " + QString::number(score));
    }
}

void MainWindow::gameOver()
{
    gameRunning = false;
    gameTimer->stop();
    enemyTimer->stop();
    bulletTimer->stop();
    enemyBulletTimer->stop();
    goldTimer->stop();

    if (score > highScore) {
        highScore = score;
        saveHighScore();
        if (highScoreText) {
            highScoreText->setPlainText("最高分: " + QString::number(highScore));
        }
    }

    QMessageBox msgBox;
    msgBox.setWindowTitle("游戏结束");
    msgBox.setText(QString("最终得分: %1\n最高分: %2\n是否重新开始？").arg(score).arg(highScore));
    msgBox.setStandardButtons(QMessageBox::Yes | QMessageBox::No);

    if (msgBox.exec() == QMessageBox::Yes) {
        for (ButterflyEnemy *enemy : enemies) {
            scene->removeItem(enemy);
            delete enemy;
        }
        enemies.clear();

        for (BubbleBullet *bullet : bullets) {
            scene->removeItem(bullet);
            delete bullet;
        }
        bullets.clear();

        for (BubbleBullet *bullet : enemyBullets) {
            scene->removeItem(bullet);
            delete bullet;
        }
        enemyBullets.clear();

        for (GoldItem *gold : goldItems) {
            scene->removeItem(gold);
            delete gold;
        }
        goldItems.clear();

        player->setPos(400 - player->pixmap().width()/2, 500);
        score = 0;
        
        player->resetHealth();
        
        gameRunning = true;
        gameTimer->start(16);
        enemyTimer->start(1500);
        bulletTimer->start(300);
        enemyBulletTimer->start(3000);
        goldTimer->start(4000);
    } else {
        close();
    }
}

FrogPlane::FrogPlane(QGraphicsItem *parent)
    : QGraphicsPixmapItem(parent), healthBar(nullptr)
{
    speed = 8;
    health = 3;
    maxHealth = 3;
    setPixmap(QPixmap("frog.png").scaled(140, 140, Qt::KeepAspectRatio));
    
    healthBar = new QGraphicsRectItem(this);
    healthBar->setRect(0, -20, pixmap().width(), 10);
    healthBar->setBrush(Qt::blue);
    healthBar->setPen(QPen(Qt::black));
}

void FrogPlane::moveUp()
{
}

void FrogPlane::moveDown()
{
}

void FrogPlane::moveLeft()
{
    if (pos().x() > 0) {
        setPos(pos().x() - speed, pos().y());
    }
}

void FrogPlane::moveRight()
{
    if (pos().x() < 800 - pixmap().width()) {
        setPos(pos().x() + speed, pos().y());
    }
}

void FrogPlane::takeDamage(int damage)
{
    health -= damage;
    if (health < 0) health = 0;
    
    if (healthBar) {
        int barWidth = (health * pixmap().width()) / maxHealth;
        healthBar->setRect(0, -20, barWidth, 10);
        
        if (health > maxHealth / 2) {
            healthBar->setBrush(Qt::blue);
        } else if (health > 0) {
            healthBar->setBrush(QColor(100, 150, 255));
        } else {
            healthBar->setBrush(Qt::gray);
        }
    }
}

void FrogPlane::resetHealth()
{
    health = 3;
    maxHealth = 3;
    if (healthBar) {
        healthBar->setRect(0, -20, pixmap().width(), 10);
        healthBar->setBrush(Qt::blue);
    }
}

ButterflyEnemy::ButterflyEnemy(bool isType1, int difficulty, QGraphicsItem *parent)
    : QObject(), QGraphicsPixmapItem(parent), type1(isType1), shootDelay(0), healthBar(nullptr)
{
    int speedMin, speedMax;
    
    switch(difficulty) {
    case 0: // Easy
        speedMin = 1;
        speedMax = 2;
        break;
    case 1: // Normal
        speedMin = 1;
        speedMax = 3;
        break;
    case 2: // Hard
        speedMin = 2;
        speedMax = 5;
        break;
    default:
        speedMin = 1;
        speedMax = 3;
    }
    
    if (type1) {
        speed = QRandomGenerator::global()->bounded(speedMin, speedMax + 1);
        setPixmap(QPixmap("butterfly_pink1.png").scaled(130, 130, Qt::KeepAspectRatio));
        health = 1;
        maxHealth = 1;
    } else {
        speed = QRandomGenerator::global()->bounded(speedMin, speedMax + 1);
        setPixmap(QPixmap("butterfly1.png").scaled(110, 110, Qt::KeepAspectRatio));
        health = 3;
        maxHealth = 3;
        
        healthBar = new QGraphicsRectItem(this);
        healthBar->setRect(0, -15, pixmap().width(), 8);
        healthBar->setBrush(Qt::red);
        healthBar->setPen(QPen(Qt::black));
    }
}

void ButterflyEnemy::takeDamage(int damage)
{
    health -= damage;
    if (health < 0) health = 0;
    
    if (healthBar) {
        int barWidth = pixmap().width() * health / maxHealth;
        healthBar->setRect(0, -15, barWidth, 8);
        healthBar->setBrush(health > maxHealth * 0.5 ? Qt::red : Qt::yellow);
    }
}

void ButterflyEnemy::updatePosition()
{
    setPos(pos().x(), pos().y() + speed);
    
    if (type1 && pos().y() > 0 && shootDelay > 0) {
        shootDelay--;
    }
}

BubbleBullet::BubbleBullet(BubbleBullet::BulletType type, QGraphicsItem *parent)
    : QGraphicsPixmapItem(parent), bulletType(type)
{
    if (bulletType == Enemy) {
        speed = 6;
        setPixmap(QPixmap("bullet_pink.png").scaled(50, 50, Qt::KeepAspectRatio));
    } else if (bulletType == Red) {
        speed = 12;
        setPixmap(QPixmap("bubble_red.png").scaled(35, 35, Qt::KeepAspectRatio));
    } else {
        speed = 10;
        setPixmap(QPixmap("bubble.png").scaled(30, 30, Qt::KeepAspectRatio));
    }
}

void BubbleBullet::updatePosition()
{
    if (bulletType == Enemy) {
        setPos(pos().x(), pos().y() + speed);
    } else {
        setPos(pos().x(), pos().y() - speed);
    }
}

GoldItem::GoldItem(QGraphicsItem *parent)
    : QGraphicsPixmapItem(parent)
{
    speed = 3;
    setPixmap(QPixmap("gold1.png").scaled(60, 60, Qt::KeepAspectRatio));
}

void GoldItem::updatePosition()
{
    setPos(pos().x(), pos().y() + speed);
}

void FrogPlane::heal(int amount)
{
    health += amount;
    if (health > maxHealth) health = maxHealth;
    
    if (healthBar) {
        int barWidth = (health * pixmap().width()) / maxHealth;
        healthBar->setRect(0, -20, barWidth, 10);
        
        if (health > maxHealth / 2) {
            healthBar->setBrush(Qt::blue);
        } else if (health > 0) {
            healthBar->setBrush(QColor(100, 150, 255));
        } else {
            healthBar->setBrush(Qt::gray);
        }
    }
}

void MainWindow::loadHighScore()
{
    QFile file("highscore.dat");
    if (file.open(QIODevice::ReadOnly)) {
        QDataStream in(&file);
        in >> highScore;
        file.close();
    } else {
        highScore = 0;
    }
}

void MainWindow::saveHighScore()
{
    QFile file("highscore.dat");
    if (file.open(QIODevice::WriteOnly)) {
        QDataStream out(&file);
        out << highScore;
        file.close();
    }
}