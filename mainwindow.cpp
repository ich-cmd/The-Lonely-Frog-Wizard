#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include <QGraphicsRectItem>
#include <QRandomGenerator>
#include <QMessageBox>
#include <QFile>
#include <QDataStream>

const double SCALE = 2.0;
const int SCREEN_WIDTH = 800 * SCALE;
const int SCREEN_HEIGHT = 600 * SCALE;

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    setWindowTitle("孤独的蛙法师");

    QRect available = QGuiApplication::primaryScreen()->availableGeometry();
    int w = qMin(SCREEN_WIDTH, available.width());
    int h = qMin(SCREEN_HEIGHT, available.height());

    scene = new QGraphicsScene(this);
    scene->setSceneRect(0, 0, w, h);

    view = new QGraphicsView(scene);
    view->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    view->setBackgroundBrush(QBrush(QImage("background.png").scaled(w, h)));
    view->setFixedSize(w, h);
    
    setCentralWidget(view);
    resize(w, h);
    move((available.width() - w) / 2, (available.height() - h) / 2);

    player = new FrogPlane();
    player->setPos(w/2 - player->pixmap().width()/2, h - player->pixmap().height() + 10 * SCALE);
    
    playerShieldEffect = new QGraphicsPixmapItem();
    playerShieldEffect->setPixmap(QPixmap("defend.png").scaled(180 * SCALE, 180 * SCALE, Qt::KeepAspectRatio));
    playerShieldEffect->setVisible(false);
    playerShieldEffect->setZValue(-1);

    score = 0;
    highScore = 0;
    loadHighScore();
    
    initAchievements();
    loadAchievements();
    gameRunning = false;
    gameStarted = false;
    difficultySelected = false;
    difficulty = Normal;
    for (int i = 0; i < 4; i++) keys[i] = 0;
    qKeyPressed = false;
    lastWasType1 = false;

    titleText = new QGraphicsTextItem();
    titleText->setPlainText("孤独的蛙法师");
    QFont font("STKaiti", 48 * SCALE, QFont::Bold, true);
    font.setItalic(true);
    titleText->setFont(font);
    titleText->setDefaultTextColor(Qt::black);
    titleText->setPos(SCREEN_WIDTH/2 - titleText->boundingRect().width()/2, 150 * SCALE);
    scene->addItem(titleText);

    difficultyText = new QGraphicsTextItem();
    difficultyText->setPlainText("选择难度：\n1 - 简单\n2 - 中等\n3 - 困难");
    QFont diffFont("STKaiti", 28 * SCALE, QFont::Bold, true);
    diffFont.setItalic(true);
    difficultyText->setFont(diffFont);
    difficultyText->setDefaultTextColor(Qt::black);
    difficultyText->setPos(SCREEN_WIDTH/2 - difficultyText->boundingRect().width()/2, 300 * SCALE);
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

    energyTimer = new QTimer(this);
    connect(energyTimer, &QTimer::timeout, this, &MainWindow::spawnEnergy);

    survivalTimer = new QTimer(this);
    connect(survivalTimer, &QTimer::timeout, this, [this]() {
        if (gameRunning) {
            currentSurvivalTime++;
        }
    });
    survivalTimer->start(1000);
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
        currentSurvivalTime = 0;
        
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
        energyTimer->start(4000);
        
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
    case Qt::Key_Space:
        if (gameRunning && player && player->getShieldCount() > 0 && !player->isShielded()) {
            player->activateShield();
            updateShieldUI();
        }
        break;
    }
}

void MainWindow::mousePressEvent(QMouseEvent *event)
{
    if (!difficultySelected && !gameStarted) {
        QPoint clickPos = event->pos();
        
        if (clickPos.y() > 300 * SCALE && clickPos.y() < 450 * SCALE) {
            if (clickPos.x() > 350 * SCALE && clickPos.x() < 450 * SCALE) {
                int difficultyRegion = (clickPos.y() - 300 * SCALE) / (50 * SCALE);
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
                killCount = 0;
                goldCount = 0;
                comboCount = 0;
                maxComboCount = 0;
                currentSurvivalTime = 0;
                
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
                highScoreText->setPos(SCREEN_WIDTH - highScoreText->boundingRect().width() - 10 * SCALE, 10 * SCALE);
                scene->addItem(highScoreText);
                
                updateShieldUI();
                
                enemyTimer->start(1500);
                bulletTimer->start(300);
                enemyBulletTimer->start(3000);
                goldTimer->start(4000);
                energyTimer->start(4000);
            }
        }
    } else if (!gameRunning && gameStarted) {
        QPoint clickPos = event->pos();
        
        if (restartButton && restartButton->contains(restartButton->mapFromScene(view->mapToScene(clickPos)))) {
            restartGame();
            return;
        }
        
        if (achievementButton && achievementButton->contains(achievementButton->mapFromScene(view->mapToScene(clickPos)))) {
            showAchievementUI();
            return;
        }
    }
}

void MainWindow::restartGame()
{
    scene->clear();
    view->setBackgroundBrush(QBrush(QImage("background.png").scaled(view->width(), view->height())));
    
    player->setPos(view->width()/2 - player->pixmap().width()/2, view->height() - player->pixmap().height() + 10 * SCALE);
    player->resetHealth();
    player->setShielded(false);
    player->setShieldCount(0);
    
    score = 0;
    killCount = 0;
    goldCount = 0;
    comboCount = 0;
    maxComboCount = 0;
    currentSurvivalTime = 0;
    difficultySelected = true;
    gameStarted = true;
    gameRunning = true;
    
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
    highScoreText->setPos(view->width() - highScoreText->boundingRect().width() - 10 * SCALE, 10 * SCALE);
    scene->addItem(highScoreText);
    
    gameTimer->start(16);
    enemyTimer->start(1500);
    bulletTimer->start(300);
    enemyBulletTimer->start(3000);
    goldTimer->start(4000);
    energyTimer->start(4000);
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
    
    if (playerShieldEffect) {
        if (player->isShielded()) {
            playerShieldEffect->setPos(player->pos().x() - 20 * SCALE, player->pos().y() - 20 * SCALE);
            if (playerShieldEffect->scene() == nullptr) {
                scene->addItem(playerShieldEffect);
            }
            playerShieldEffect->setVisible(true);
        } else {
            playerShieldEffect->setVisible(false);
        }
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
    
    QList<EnergyItem*> energyItemsCopy = energyItems;
    for (EnergyItem *energy : energyItemsCopy) {
        if (energy) {
            energy->updatePosition();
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

    int x = QRandomGenerator::global()->bounded(SCREEN_WIDTH - enemy->pixmap().width());
    enemy->setPos(x, -enemy->pixmap().height());
    scene->addItem(enemy);
    enemies.append(enemy);
}

void MainWindow::shootBullet()
{
    if (!gameRunning) return;

    int bulletDamage = player->isPoweredUp() ? 3 : 1;
    BubbleBullet *bullet = new BubbleBullet(BubbleBullet::Normal, bulletDamage);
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
    int x = QRandomGenerator::global()->bounded(SCREEN_WIDTH - gold->pixmap().width());
    gold->setPos(x, -gold->pixmap().height());
    scene->addItem(gold);
    goldItems.append(gold);
}

void MainWindow::checkCollisions()
{
    if (!player || !gameRunning) return;
    
    QSet<ButterflyEnemy*> enemiesToRemoveSet;
    QSet<BubbleBullet*> bulletsToRemoveSet;
    QSet<BubbleBullet*> redBulletsToRemoveSet;
    QSet<BubbleBullet*> enemyBulletsToRemoveSet;
    QSet<GoldItem*> goldItemsToRemoveSet;
    bool scoreChanged = false;

    for (auto it = enemies.begin(); it != enemies.end(); ) {
        ButterflyEnemy *enemy = *it;
        
        if (enemy->pos().y() > SCREEN_HEIGHT - 100 * SCALE) {
            gameOver();
            return;
        }

        if (player->collidesWithItem(enemy)) {
            if (!player->isShielded()) {
                player->takeDamage(1);
                if (!player->isAlive()) {
                    gameOver();
                    return;
                }
            }
            enemiesToRemoveSet.insert(enemy);
        }

        bool enemyHit = false;
        for (auto bulletIt = bullets.begin(); bulletIt != bullets.end(); ) {
            BubbleBullet *bullet = *bulletIt;
            if (!enemy->isType1() && enemy->collidesWithItem(bullet)) {
                bulletsToRemoveSet.insert(bullet);
                enemy->takeDamage(bullet->getDamage());
                if (!enemy->isAlive()) {
                    enemiesToRemoveSet.insert(enemy);
                    score += 100;
                    scoreChanged = true;
                    enemyHit = true;
                    totalKills++;
                    killCount++;
                    comboCount++;
                    if (comboCount > maxComboCount) {
                        maxComboCount = comboCount;
                    }
                    
                    if (QRandomGenerator::global()->bounded(100) < 20) {
                        player->addShield();
                        updateShieldUI();
                    }
                    break;
                }
            }
            ++bulletIt;
        }

        if (!enemyHit && enemy->isType1()) {
            for (auto bulletIt = redBullets.begin(); bulletIt != redBullets.end(); ) {
                BubbleBullet *bullet = *bulletIt;
                if (enemy->collidesWithItem(bullet)) {
                    redBulletsToRemoveSet.insert(bullet);
                    enemiesToRemoveSet.insert(enemy);
                    score += 100;
                    scoreChanged = true;
                    totalKills++;
                    
                    if (QRandomGenerator::global()->bounded(100) < 20) {
                        player->addShield();
                        updateShieldUI();
                    }
                    break;
                }
                ++bulletIt;
            }
        }
        
        if (enemiesToRemoveSet.contains(enemy)) {
            scene->removeItem(enemy);
            it = enemies.erase(it);
            delete enemy;
        } else {
            ++it;
        }
    }

    for (auto it = bullets.begin(); it != bullets.end(); ) {
        BubbleBullet *bullet = *it;
        if (bullet->pos().y() < -bullet->pixmap().height()) {
            bulletsToRemoveSet.insert(bullet);
        }
        if (bulletsToRemoveSet.contains(bullet)) {
            scene->removeItem(bullet);
            it = bullets.erase(it);
            delete bullet;
        } else {
            ++it;
        }
    }

    for (auto it = redBullets.begin(); it != redBullets.end(); ) {
        BubbleBullet *bullet = *it;
        if (bullet->pos().y() < -bullet->pixmap().height()) {
            redBulletsToRemoveSet.insert(bullet);
        }
        if (redBulletsToRemoveSet.contains(bullet)) {
            scene->removeItem(bullet);
            it = redBullets.erase(it);
            delete bullet;
        } else {
            ++it;
        }
    }

    for (auto it = enemyBullets.begin(); it != enemyBullets.end(); ) {
        BubbleBullet *bullet = *it;
        bool shouldRemove = false;
        
        if (bullet->pos().y() > SCREEN_HEIGHT) {
            shouldRemove = true;
        } else if (player->collidesWithItem(bullet)) {
            if (!player->isShielded()) {
                player->takeDamage(1);
                if (!player->isAlive()) {
                    gameOver();
                    return;
                }
            }
            shouldRemove = true;
        }
        
        if (shouldRemove) {
            scene->removeItem(bullet);
            it = enemyBullets.erase(it);
            delete bullet;
        } else {
            ++it;
        }
    }

    for (auto it = goldItems.begin(); it != goldItems.end(); ) {
        GoldItem *gold = *it;
        bool shouldRemove = false;
        
        if (gold->pos().y() > SCREEN_HEIGHT) {
            shouldRemove = true;
        } else if (player->collidesWithItem(gold)) {
            player->heal(1);
            totalGold++;
            goldCount++;
            comboCount++;
            if (comboCount > maxComboCount) {
                maxComboCount = comboCount;
            }
            shouldRemove = true;
        }
        
        if (shouldRemove) {
            scene->removeItem(gold);
            it = goldItems.erase(it);
            delete gold;
        } else {
            ++it;
        }
    }

    for (auto it = energyItems.begin(); it != energyItems.end(); ) {
        EnergyItem *energy = *it;
        bool shouldRemove = false;
        
        if (energy->pos().y() > SCREEN_HEIGHT) {
            shouldRemove = true;
        } else if (player->collidesWithItem(energy)) {
            player->setPoweredUp(true);
            QTimer::singleShot(3000, player, &FrogPlane::resetHealth);
            shouldRemove = true;
        }
        
        if (shouldRemove) {
            scene->removeItem(energy);
            it = energyItems.erase(it);
            delete energy;
        } else {
            ++it;
        }
    }

    if (scoreChanged && scoreText) {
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
    energyTimer->stop();
    
    if (currentSurvivalTime > longestSurvivalTime) {
        longestSurvivalTime = currentSurvivalTime;
    }
    checkAchievements();

    if (score > highScore) {
        highScore = score;
        saveHighScore();
    }

    scene->clear();
    
    int w = view->width();
    int h = view->height();

    QGraphicsRectItem *overlay = new QGraphicsRectItem(0, 0, w, h);
    overlay->setBrush(QColor(0, 0, 0, 120));
    overlay->setPen(Qt::NoPen);
    scene->addItem(overlay);

    QGraphicsTextItem *gameOverText = new QGraphicsTextItem();
    gameOverText->setPlainText("游戏结束");
    QFont titleFont("STKaiti", 56 * SCALE, QFont::Bold);
    gameOverText->setFont(titleFont);
    gameOverText->setDefaultTextColor(Qt::white);
    gameOverText->setPos(w/2 - gameOverText->boundingRect().width()/2, 60 * SCALE);
    scene->addItem(gameOverText);

    animatedScore = 0;
    scoreDisplayText = new QGraphicsTextItem();
    scoreDisplayText->setPlainText("得分: 0");
    QFont scoreFont("STKaiti", 40 * SCALE, QFont::Bold);
    scoreDisplayText->setFont(scoreFont);
    scoreDisplayText->setDefaultTextColor(Qt::yellow);
    scoreDisplayText->setPos(w/2 - scoreDisplayText->boundingRect().width()/2, 150 * SCALE);
    scene->addItem(scoreDisplayText);

    scoreAnimationTimer = new QTimer(this);
    connect(scoreAnimationTimer, &QTimer::timeout, this, &MainWindow::updateScoreAnimation);
    scoreAnimationTimer->start(20);

    int stars = calculateStars(score);
    QString ratingStr;
    for (int i = 0; i < 5; i++) {
        ratingStr += (i < stars) ? "⭐" : "☆";
    }
    QGraphicsTextItem *ratingText = new QGraphicsTextItem();
    ratingText->setPlainText(ratingStr);
    QFont starFont("Arial", 36 * SCALE);
    ratingText->setFont(starFont);
    ratingText->setPos(w/2 - ratingText->boundingRect().width()/2, 220 * SCALE);
    scene->addItem(ratingText);

    QString comment = getComment(stars);
    QGraphicsTextItem *commentText = new QGraphicsTextItem();
    commentText->setPlainText(comment);
    QFont subFont("STKaiti", 26 * SCALE);
    commentText->setFont(subFont);
    commentText->setDefaultTextColor(Qt::lightGray);
    commentText->setPos(w/2 - commentText->boundingRect().width()/2, 290 * SCALE);
    scene->addItem(commentText);

    QString statsStr = QString("击杀: %1  |  金币: %2  |  时间: %3分%4秒  |  连击: %5")
        .arg(killCount).arg(goldCount).arg(currentSurvivalTime / 60).arg(currentSurvivalTime % 60).arg(maxComboCount);
    QGraphicsTextItem *statsText = new QGraphicsTextItem();
    statsText->setPlainText(statsStr);
    statsText->setFont(QFont("STKaiti", 18 * SCALE));
    statsText->setDefaultTextColor(QColor(200, 200, 200));
    statsText->setPos(w/2 - statsText->boundingRect().width()/2, 360 * SCALE);
    scene->addItem(statsText);

    QGraphicsTextItem *highScoreText = new QGraphicsTextItem();
    highScoreText->setPlainText("最高分: " + QString::number(highScore));
    highScoreText->setFont(QFont("STKaiti", 18 * SCALE));
    highScoreText->setDefaultTextColor(Qt::cyan);
    highScoreText->setPos(w/2 - highScoreText->boundingRect().width()/2, 390 * SCALE);
    scene->addItem(highScoreText);

    restartButton = new QGraphicsPixmapItem();
    restartButton->setPixmap(QPixmap("restart1.png").scaled(120 * SCALE, 120 * SCALE, Qt::KeepAspectRatio));
    restartButton->setPos(w/2 - 60 * SCALE, 400 * SCALE);
    restartButton->setData(0, "restart");
    scene->addItem(restartButton);

    achievementButton = new QGraphicsPixmapItem();
    achievementButton->setPixmap(QPixmap("achievements.png").scaled(60 * SCALE, 60 * SCALE, Qt::KeepAspectRatio));
    achievementButton->setPos(w - 90 * SCALE, 20 * SCALE);
    scene->addItem(achievementButton);
}

int MainWindow::calculateStars(int score)
{
    if (score >= 5000) return 5;
    if (score >= 3000) return 4;
    if (score >= 1500) return 3;
    if (score >= 500) return 2;
    return 1;
}

QString MainWindow::getComment(int stars)
{
    switch(stars) {
    case 5: return "🌟 完美！你是真正的大师！";
    case 4: return "🎉 太棒了！继续保持！";
    case 3: return "👍 不错！还有进步空间！";
    case 2: return "💪 加油！你可以做得更好！";
    default: return "🌱 再接再厉！";
    }
}

void MainWindow::updateScoreAnimation()
{
    if (animatedScore < score) {
        int increment = qMin(score - animatedScore, 10);
        animatedScore += increment;
        scoreDisplayText->setPlainText("得分: " + QString::number(animatedScore));
    } else {
        scoreAnimationTimer->stop();
        scoreDisplayText->setPlainText("得分: " + QString::number(score));
    }
}

FrogPlane::FrogPlane(QGraphicsItem *parent)
    : QGraphicsPixmapItem(parent), healthBar(nullptr)
{
    speed = 8 * SCALE;
    health = 3;
    maxHealth = 3;
    poweredUp = false;
    shielded = false;
    shieldCount = 0;
    setPixmap(QPixmap("frog.png").scaled(140 * SCALE, 140 * SCALE, Qt::KeepAspectRatio));
    
    healthBar = new QGraphicsRectItem(this);
    healthBar->setRect(0, -20 * SCALE, pixmap().width(), 10 * SCALE);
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
    if (pos().x() < SCREEN_WIDTH - pixmap().width()) {
        setPos(pos().x() + speed, pos().y());
    }
}

void FrogPlane::takeDamage(int damage)
{
    health -= damage;
    if (health < 0) health = 0;
    
    if (healthBar) {
        int barWidth = (health * pixmap().width()) / maxHealth;
        healthBar->setRect(0, -20 * SCALE, barWidth, 10 * SCALE);
        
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
    poweredUp = false;
    shielded = false;
    shieldCount = 0;
    if (healthBar) {
        healthBar->setRect(0, -20 * SCALE, pixmap().width(), 10 * SCALE);
        healthBar->setBrush(Qt::blue);
    }
}

void FrogPlane::setPoweredUp(bool powered)
{
    poweredUp = powered;
}

void FrogPlane::setShielded(bool shield)
{
    shielded = shield;
}

void FrogPlane::addShield(int count)
{
    shieldCount += count;
}

void FrogPlane::setShieldCount(int count)
{
    shieldCount = count;
}

bool FrogPlane::activateShield()
{
    if (shieldCount > 0 && !shielded) {
        shieldCount--;
        shielded = true;
        QTimer::singleShot(5000, this, [this]() {
            shielded = false;
        });
        return true;
    }
    return false;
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
        speed = QRandomGenerator::global()->bounded(speedMin, speedMax + 1) * SCALE;
        setPixmap(QPixmap("butterfly_pink1.png").scaled(130 * SCALE, 130 * SCALE, Qt::KeepAspectRatio));
        health = 1;
        maxHealth = 1;
    } else {
        speed = QRandomGenerator::global()->bounded(speedMin, speedMax + 1) * SCALE;
        setPixmap(QPixmap("butterfly1.png").scaled(110 * SCALE, 110 * SCALE, Qt::KeepAspectRatio));
        health = 3;
        maxHealth = 3;
        
        healthBar = new QGraphicsRectItem(this);
        healthBar->setRect(0, -15 * SCALE, pixmap().width(), 8 * SCALE);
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
        healthBar->setRect(0, -15 * SCALE, barWidth, 8 * SCALE);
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

BubbleBullet::BubbleBullet(BubbleBullet::BulletType type, int damageVal, QGraphicsItem *parent)
    : QGraphicsPixmapItem(parent), bulletType(type), damage(damageVal)
{
    if (bulletType == Enemy) {
        speed = 6 * SCALE;
        setPixmap(QPixmap("bullet_pink.png").scaled(50 * SCALE, 50 * SCALE, Qt::KeepAspectRatio));
    } else if (bulletType == Red) {
        speed = 12 * SCALE;
        setPixmap(QPixmap("bubble_red.png").scaled(35 * SCALE, 35 * SCALE, Qt::KeepAspectRatio));
    } else {
        speed = 10 * SCALE;
        setPixmap(QPixmap("bubble.png").scaled(30 * damage * SCALE, 30 * damage * SCALE, Qt::KeepAspectRatio));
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
    speed = 3 * SCALE;
    setPixmap(QPixmap("gold.png").scaled(60 * SCALE, 60 * SCALE, Qt::KeepAspectRatio));
}

void GoldItem::updatePosition()
{
    setPos(pos().x(), pos().y() + speed);
}

EnergyItem::EnergyItem(QGraphicsItem *parent)
    : QGraphicsPixmapItem(parent)
{
    speed = 2 * SCALE;
    setPixmap(QPixmap("bubble_purple.png").scaled(50 * SCALE, 50 * SCALE, Qt::KeepAspectRatio));
}

void EnergyItem::updatePosition()
{
    setPos(pos().x(), pos().y() + speed);
}

void FrogPlane::heal(int amount)
{
    health += amount;
    if (health > maxHealth) health = maxHealth;
    
    if (healthBar) {
        int barWidth = (health * pixmap().width()) / maxHealth;
        healthBar->setRect(0, -20 * SCALE, barWidth, 10 * SCALE);
        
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

void MainWindow::spawnEnergy()
{
    if (!gameRunning) return;
    
    if (QRandomGenerator::global()->bounded(100) < 30) {
        EnergyItem *energy = new EnergyItem();
        int x = QRandomGenerator::global()->bounded(SCREEN_WIDTH - energy->pixmap().width());
        energy->setPos(x, -energy->pixmap().height());
        scene->addItem(energy);
        energyItems.append(energy);
    }
}

void MainWindow::updateShieldUI()
{
    for (QGraphicsPixmapItem *icon : shieldIcons) {
        scene->removeItem(icon);
        delete icon;
    }
    shieldIcons.clear();
    
    int shieldCount = player ? player->getShieldCount() : 0;
    int iconSize = 50 * SCALE;
    int spacing = 8 * SCALE;
    int startX = SCREEN_WIDTH - iconSize - 15 * SCALE;
    int startY = 50 * SCALE;
    
    for (int i = 0; i < shieldCount; i++) {
        QGraphicsPixmapItem *icon = new QGraphicsPixmapItem();
        icon->setPixmap(QPixmap("defend.png").scaled(iconSize, iconSize, Qt::KeepAspectRatio));
        icon->setPos(startX - i * (iconSize + spacing), startY);
        scene->addItem(icon);
        shieldIcons.append(icon);
    }
}

void MainWindow::initAchievements()
{
    // 击杀成就：10, 50, 100
    killAchievements[0] = {"新手猎人", 10, false};
    killAchievements[1] = {"熟练猎手", 50, false};
    killAchievements[2] = {"大师猎手", 100, false};
    
    // 金币成就：50, 200, 500
    goldAchievements[0] = {"金币初学者", 50, false};
    goldAchievements[1] = {"小富翁", 200, false};
    goldAchievements[2] = {"大富翁", 500, false};
    
    // 时间成就：60秒, 300秒, 600秒
    timeAchievements[0] = {"初来乍到", 60, false};
    timeAchievements[1] = {"坚持不懈", 300, false};
    timeAchievements[2] = {"马拉松选手", 600, false};
    
    totalKills = 0;
    totalGold = 0;
    longestSurvivalTime = 0;
}

void MainWindow::checkAchievements()
{
    QStringList unlockedAchievements;
    
    for (int i = 0; i < 3; i++) {
        if (!killAchievements[i].unlocked && totalKills >= killAchievements[i].target) {
            killAchievements[i].unlocked = true;
            unlockedAchievements.append(killAchievements[i].name);
        }
        if (!goldAchievements[i].unlocked && totalGold >= goldAchievements[i].target) {
            goldAchievements[i].unlocked = true;
            unlockedAchievements.append(goldAchievements[i].name);
        }
        if (!timeAchievements[i].unlocked && longestSurvivalTime >= timeAchievements[i].target) {
            timeAchievements[i].unlocked = true;
            unlockedAchievements.append(timeAchievements[i].name);
        }
    }
    
    if (!unlockedAchievements.isEmpty()) {
        saveAchievements();
        
        if (!gameRunning) {
            QString achievementText = "🎉 成就解锁！\n\n";
            foreach (QString name, unlockedAchievements) {
                achievementText += "⭐ " + name + "\n";
            }
            
            QGraphicsTextItem *achievementPopup = new QGraphicsTextItem();
            achievementPopup->setPlainText(achievementText);
            QFont popupFont("STKaiti", 28 * SCALE, QFont::Bold);
            achievementPopup->setFont(popupFont);
            achievementPopup->setDefaultTextColor(Qt::yellow);
            
            int w = view->width();
            int h = view->height();
            achievementPopup->setPos(w/2 - achievementPopup->boundingRect().width()/2, h/2 - achievementPopup->boundingRect().height()/2);
            
            QGraphicsRectItem *popupBg = new QGraphicsRectItem(achievementPopup->pos().x() - 20 * SCALE, 
                                                               achievementPopup->pos().y() - 20 * SCALE,
                                                               achievementPopup->boundingRect().width() + 40 * SCALE,
                                                               achievementPopup->boundingRect().height() + 40 * SCALE);
            popupBg->setBrush(QColor(0, 0, 0, 200));
            QPen popupPen(Qt::yellow, 2 * SCALE);
            popupBg->setPen(popupPen);
            
            scene->addItem(popupBg);
            scene->addItem(achievementPopup);
            
            QTimer::singleShot(3000, this, [this, popupBg, achievementPopup]() {
                scene->removeItem(popupBg);
                scene->removeItem(achievementPopup);
                delete popupBg;
                delete achievementPopup;
            });
        }
    }
    
    saveAchievements();
}

QString MainWindow::showAchievement(Achievement &ach, const QString &type)
{
    return QString("🎉 %s\n%s成就达成！\n").arg(ach.name).arg(type);
}

void MainWindow::saveAchievements()
{
    QFile file("achievements.dat");
    if (file.open(QIODevice::WriteOnly)) {
        QDataStream out(&file);
        out << totalKills << totalGold << longestSurvivalTime;
        
        for (int i = 0; i < 3; i++) {
            out << killAchievements[i].unlocked;
            out << goldAchievements[i].unlocked;
            out << timeAchievements[i].unlocked;
        }
        file.close();
    }
}

void MainWindow::loadAchievements()
{
    QFile file("achievements.dat");
    if (file.open(QIODevice::ReadOnly)) {
        QDataStream in(&file);
        in >> totalKills >> totalGold >> longestSurvivalTime;
        
        for (int i = 0; i < 3; i++) {
            in >> killAchievements[i].unlocked;
            in >> goldAchievements[i].unlocked;
            in >> timeAchievements[i].unlocked;
        }
        file.close();
    }
}

void MainWindow::showAchievementUI()
{
    int w = view->width();
    int h = view->height();
    
    achievementScene = new QGraphicsScene(this);
    achievementScene->setBackgroundBrush(QBrush(QPixmap("background4.png").scaled(w, h)));
    
    achievementView = new QGraphicsView(achievementScene, this);
    achievementView->setGeometry(0, 0, w, h);
    achievementView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    achievementView->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    achievementView->show();
    
    QGraphicsTextItem *title = new QGraphicsTextItem();
    title->setPlainText("🏆 成就系统");
    QFont titleFont("STKaiti", 32 * SCALE, QFont::Bold);
    title->setFont(titleFont);
    title->setDefaultTextColor(Qt::darkBlue);
    title->setPos(w/2 - title->boundingRect().width()/2, 20 * SCALE);
    achievementScene->addItem(title);
    
    int col1X = 60 * SCALE;
    int col2X = w/2 + 40 * SCALE;
    int iconSize = 50 * SCALE;
    int rowSpacing = 55 * SCALE;
    
    QGraphicsTextItem *killTitle = new QGraphicsTextItem();
    killTitle->setPlainText("击杀成就");
    QFont sectionFont("STKaiti", 22 * SCALE, QFont::Bold);
    killTitle->setFont(sectionFont);
    killTitle->setDefaultTextColor(Qt::darkRed);
    killTitle->setPos(col1X, 70 * SCALE);
    achievementScene->addItem(killTitle);
    
    for (int i = 0; i < 3; i++) {
        QGraphicsPixmapItem *icon = new QGraphicsPixmapItem();
        icon->setPixmap(QPixmap(QString("a%1.png").arg(i + 1)).scaled(iconSize, iconSize, Qt::KeepAspectRatio));
        icon->setPos(col1X, 105 * SCALE + i * rowSpacing);
        if (!killAchievements[i].unlocked) {
            icon->setOpacity(0.4);
        }
        achievementScene->addItem(icon);
        
        QGraphicsTextItem *text = new QGraphicsTextItem();
        QString status = killAchievements[i].unlocked ? "✅" : "🔒";
        text->setPlainText(status + " " + killAchievements[i].name);
        QFont itemFont("STKaiti", 18 * SCALE);
        text->setFont(itemFont);
        text->setDefaultTextColor(killAchievements[i].unlocked ? Qt::darkGreen : Qt::gray);
        text->setPos(col1X + iconSize + 10 * SCALE, 110 * SCALE + i * rowSpacing);
        achievementScene->addItem(text);
        achievementTexts.append(text);
        
        QGraphicsTextItem *targetText = new QGraphicsTextItem();
        targetText->setPlainText("目标: " + QString::number(killAchievements[i].target) + " 击杀");
        QFont targetFont("STKaiti", 14 * SCALE);
        targetText->setFont(targetFont);
        targetText->setDefaultTextColor(Qt::darkGray);
        targetText->setPos(col1X + iconSize + 10 * SCALE, 135 * SCALE + i * rowSpacing);
        achievementScene->addItem(targetText);
        achievementTexts.append(targetText);
    }
    
    QGraphicsTextItem *goldTitle = new QGraphicsTextItem();
    goldTitle->setPlainText("金币成就");
    goldTitle->setFont(sectionFont);
    goldTitle->setDefaultTextColor(QColor(184, 134, 11));
    goldTitle->setPos(col2X, 70 * SCALE);
    achievementScene->addItem(goldTitle);
    
    for (int i = 0; i < 3; i++) {
        QGraphicsPixmapItem *icon = new QGraphicsPixmapItem();
        icon->setPixmap(QPixmap(QString("a%1.png").arg(i + 4)).scaled(iconSize, iconSize, Qt::KeepAspectRatio));
        icon->setPos(col2X, 105 * SCALE + i * rowSpacing);
        if (!goldAchievements[i].unlocked) {
            icon->setOpacity(0.4);
        }
        achievementScene->addItem(icon);
        
        QGraphicsTextItem *text = new QGraphicsTextItem();
        QString status = goldAchievements[i].unlocked ? "✅" : "🔒";
        text->setPlainText(status + " " + goldAchievements[i].name);
        QFont itemFont("STKaiti", 18 * SCALE);
        text->setFont(itemFont);
        text->setDefaultTextColor(goldAchievements[i].unlocked ? Qt::darkGreen : Qt::gray);
        text->setPos(col2X + iconSize + 10 * SCALE, 110 * SCALE + i * rowSpacing);
        achievementScene->addItem(text);
        achievementTexts.append(text);
        
        QGraphicsTextItem *targetText = new QGraphicsTextItem();
        targetText->setPlainText("目标: " + QString::number(goldAchievements[i].target) + " 金币");
        QFont targetFont("STKaiti", 14 * SCALE);
        targetText->setFont(targetFont);
        targetText->setDefaultTextColor(Qt::darkGray);
        targetText->setPos(col2X + iconSize + 10 * SCALE, 135 * SCALE + i * rowSpacing);
        achievementScene->addItem(targetText);
        achievementTexts.append(targetText);
    }
    
    QGraphicsTextItem *timeTitle = new QGraphicsTextItem();
    timeTitle->setPlainText("时间成就");
    timeTitle->setFont(sectionFont);
    timeTitle->setDefaultTextColor(Qt::darkBlue);
    timeTitle->setPos(w/2 - timeTitle->boundingRect().width()/2, 280 * SCALE);
    achievementScene->addItem(timeTitle);
    
    int timeColSpacing = 250 * SCALE;
    int timeStartX = w/2 - timeColSpacing * 1.5;
    
    for (int i = 0; i < 3; i++) {
        QGraphicsPixmapItem *icon = new QGraphicsPixmapItem();
        icon->setPixmap(QPixmap(QString("a%1.png").arg(i + 7)).scaled(iconSize, iconSize, Qt::KeepAspectRatio));
        icon->setPos(timeStartX + i * timeColSpacing, 315 * SCALE);
        if (!timeAchievements[i].unlocked) {
            icon->setOpacity(0.4);
        }
        achievementScene->addItem(icon);
        
        QGraphicsTextItem *text = new QGraphicsTextItem();
        QString status = timeAchievements[i].unlocked ? "✅" : "🔒";
        text->setPlainText(status + " " + timeAchievements[i].name);
        QFont itemFont("STKaiti", 18 * SCALE);
        text->setFont(itemFont);
        text->setDefaultTextColor(timeAchievements[i].unlocked ? Qt::darkGreen : Qt::gray);
        text->setPos(timeStartX + i * timeColSpacing + iconSize + 10 * SCALE, 320 * SCALE);
        achievementScene->addItem(text);
        achievementTexts.append(text);
        
        QGraphicsTextItem *targetText = new QGraphicsTextItem();
        QString timeStr = QString::number(timeAchievements[i].target / 60) + "分钟";
        targetText->setPlainText("目标: " + timeStr);
        QFont targetFont("STKaiti", 14 * SCALE);
        targetText->setFont(targetFont);
        targetText->setDefaultTextColor(Qt::darkGray);
        targetText->setPos(timeStartX + i * timeColSpacing + iconSize + 10 * SCALE, 345 * SCALE);
        achievementScene->addItem(targetText);
        achievementTexts.append(targetText);
    }
    
    QGraphicsTextItem *backText = new QGraphicsTextItem();
    backText->setPlainText("点击任意位置返回");
    QFont backFont("STKaiti", 18 * SCALE);
    backText->setFont(backFont);
    backText->setDefaultTextColor(Qt::darkBlue);
    backText->setPos(w/2 - backText->boundingRect().width()/2, h - 50 * SCALE);
    achievementScene->addItem(backText);
    achievementTexts.append(backText);
    
    QGraphicsRectItem *clickArea = new QGraphicsRectItem(0, 0, w, h);
    clickArea->setBrush(Qt::transparent);
    clickArea->setPen(Qt::NoPen);
    clickArea->setZValue(100);
    clickArea->setFlag(QGraphicsItem::ItemIsFocusable);
    clickArea->setFocus();
    achievementScene->addItem(clickArea);
    
    achievementView->installEventFilter(this);
}

void MainWindow::closeAchievementUI()
{
    if (achievementView) {
        achievementView->removeEventFilter(this);
        achievementView->hide();
        delete achievementView;
        achievementView = nullptr;
    }
    
    for (QGraphicsTextItem *text : achievementTexts) {
        delete text;
    }
    achievementTexts.clear();
    
    if (achievementScene) {
        delete achievementScene;
        achievementScene = nullptr;
    }
}

bool MainWindow::eventFilter(QObject *obj, QEvent *event)
{
    if (obj == achievementView && event->type() == QEvent::MouseButtonPress) {
        closeAchievementUI();
        return true;
    }
    return QMainWindow::eventFilter(obj, event);
}