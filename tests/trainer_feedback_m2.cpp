#include "Explorer.h"
#include <QImage>
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <QtTest>

// Paint via the public base-class interface, not the protected override.
static QImage renderTrainer(QGraphicsItem* item)
{
    QImage image(32, 32, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.translate(4, 8);
    QStyleOptionGraphicsItem option;
    item->paint(&painter, &option, nullptr);
    return image;
}

class TrainerFeedbackTest : public QObject
{
    Q_OBJECT
private slots:
    void walkingAndDamage();
};

void TrainerFeedbackTest::walkingAndDamage()
{
    Explorer a(Qt::green, 24, 24, 100);
    Explorer b(Qt::blue, 48, 24, 100);
    a.setSpriteSheet(":/sprites/trainer1.png");
    b.setSpriteSheet(":/sprites/trainer2.png");
    QVERIFY(!QImage(":/sprites/trainer1.png").isNull());
    QImage idle = renderTrainer(&a);
    QImage other = renderTrainer(&b);
    a.startStepTo(1, 2);
    QVERIFY(a.isMoving());
    QVERIFY(renderTrainer(&a) != idle);
    QCOMPARE(renderTrainer(&b), other);
    a.placeAt(1, 1);
    QCOMPARE(renderTrainer(&a), idle);
    a.takeDamage(10);
    QCOMPARE(a.getHealth(), 90);
    QCOMPARE(a.opacity(), 1.0);
    QVERIFY(renderTrainer(&a) != idle);
    QCOMPARE(renderTrainer(&b), other);
    a.takeDamage(10);
    QCOMPARE(a.getHealth(), 90); // protected
    QTest::qWait(770);
    a.updateDamageFeedback();
    QCOMPARE(renderTrainer(&a), idle);
    a.takeDamage(10);
    QCOMPARE(a.getHealth(), 80);
    a.reset();
    QCOMPARE(a.getHealth(), 100);
    QCOMPARE(renderTrainer(&a), idle);
}

QTEST_MAIN(TrainerFeedbackTest)
#include "trainer_feedback_m2.moc"
