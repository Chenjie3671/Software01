#include "artwork.h"
#include <QPainter>
#include <QPainterPath>
#include <QApplication>
#include <QLocale>
#include <cmath>

QFont typeface(int pixels, QFont::Weight weight) {
    QFont f = QApplication::font();
    f.setPixelSize(pixels);
    f.setWeight(weight);
    return f;
}
QIcon symbol(const QString &name, const QColor &color) {
    QPixmap pm(96, 96);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(4, 4);
    p.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    if (name == "plus") {
        p.drawLine(5, 12, 19, 12);
        p.drawLine(12, 5, 12, 19);
    }
    if (name == "search") {
        p.drawEllipse(QRectF(4, 4, 12.5, 12.5));
        p.drawLine(15, 15, 20, 20);
    }
    if (name == "left" || name == "right" || name == "down") {
        p.translate(12, 12);
        p.rotate(name == "left" ? 180 : name == "down" ? 90 : 0);
        p.drawPolyline(QPolygonF{{-2.5, -5}, {2.5, 0}, {-2.5, 5}});
    }
    if (name == "check")
        p.drawPolyline(QPolygonF{{4, 12}, {10, 18}, {20, 6}});
    if (name == "calendar") {
        p.drawRoundedRect(QRectF(3, 5, 18, 16), 3, 3);
        p.drawLine(3, 10, 21, 10);
        p.drawLine(8, 3, 8, 7);
        p.drawLine(16, 3, 16, 7);
        p.drawPoint(9, 15);
        p.drawPoint(15, 15);
    }
    if (name == "dot") {
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        p.drawEllipse(QPointF(12, 12), 7, 7);
    }
    if (name == "logo") {
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#157e72"));
        p.drawRoundedRect(QRectF(0, 0, 24, 24), 6.5, 6.5);
        p.setBrush(QColor("#ffce87"));
        p.drawEllipse(QPointF(16.5, 7.5), 3, 3);
        p.setBrush(Qt::white);
        p.drawPolygon(QPolygonF{{3, 17.5}, {10, 7}, {14, 13}, {16.5, 10.8}, {21, 17.5}});
        p.setBrush(QColor("#8dd8bf"));
        p.drawPolygon(QPolygonF{{9, 17.5}, {16.5, 10.8}, {21, 17.5}});
    }
    p.end();
    return QIcon(pm);
}

void Landscape::paintEvent(QPaintEvent *) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const int w = width();
    QPainterPath clip;
    clip.addRoundedRect(QRectF(0, 0, w, height() + 18), 16, 16);
    p.setClipPath(clip);
    QLinearGradient sky(0, 0, w, 124);
    sky.setColorAt(0, QColor("#ddf2eb"));
    sky.setColorAt(1, QColor("#fff0ce"));
    p.fillRect(rect(), sky);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#ffdfa4"));
    p.drawEllipse(QPointF(w - 67, 53), 31, 31);
    p.setBrush(QColor("#ffb566"));
    p.drawEllipse(QPointF(w - 67, 53), 25, 25);
    p.save();
    p.scale(w / 340., 1);
    auto ridge = [&](const QPolygonF &points, const char *color) {
        QPainterPath path;
        path.moveTo(0, 160);
        for (auto v : points)
            path.lineTo(v);
        path.lineTo(340, 160);
        path.closeSubpath();
        p.fillPath(path, QColor(color));
    };
    ridge({{0, 107},
           {36, 100},
           {54, 104},
           {120, 80},
           {147, 89},
           {180, 76},
           {195, 80},
           {241, 54},
           {250, 60},
           {261, 59},
           {318, 90},
           {340, 79}},
          "#b5dacf");
    ridge({{0, 112},
           {65, 97},
           {84, 101},
           {115, 95},
           {148, 107},
           {199, 88},
           {215, 92},
           {249, 78},
           {270, 84},
           {315, 61},
           {340, 67}},
          "#82bfb2");
    ridge({{0, 122},
           {59, 108},
           {99, 112},
           {143, 103},
           {190, 116},
           {229, 110},
           {279, 91},
           {304, 92},
           {340, 76}},
          "#45998d");
    ridge({{0, 122}, {58, 123}, {111, 119}, {157, 123}, {199, 118}, {340, 124}}, "#bce3cf");
    ridge({{0, 137}, {48, 130}, {93, 136}, {161, 139}, {208, 130}, {239, 126}, {296, 103}, {340, 92}},
          "#287b71");
    auto pine = [&](double x, double y, double h, const QColor &c) {
        p.setBrush(c);
        p.drawRect(QRectF(x - h * .024, y - h * .75, h * .048, h * .78));
        for (int i = 0; i < 4; i++) {
            const double b = y - h * (.64 - .17 * i), r = h * (.098 + i * .031);
            p.drawPolygon(QPolygonF{{x, b - h * .36}, {x - r, b}, {x, b - h * .05}, {x + r, b}});
        }
    };
    for (int i = 0; i < 25; i++)
        pine(239 + 4.4 * i, 128 - i * 1.41, 10 + (i * 19) % 21, QColor("#287b71"));
    ridge({{0, 126}, {55, 135}, {110, 147}, {171, 149}, {225, 144}, {269, 138}, {340, 110}}, "#155e59");
    for (int i = 0; i < 14; i++)
        pine(3 + i * 6, 130 + i * 1.45, 12 + (i * 11) % 24, QColor("#155e59"));
    pine(308, 132, 65, QColor("#155e59"));
    pine(327, 122, 44, QColor("#155e59"));
    pine(289, 136, 36, QColor("#155e59"));
    p.restore();
    p.setPen(QPen(QColor("#467f75"), 1.5, Qt::SolidLine, Qt::RoundCap));
    for (auto at : QPolygonF{{w - 123., 41}, {w - 142., 52}, {w - 112., 27}}) {
        QPainterPath bird;
        bird.moveTo(at);
        bird.quadTo(at + QPointF(4, 0), at + QPointF(6, 3));
        bird.quadTo(at + QPointF(9, -1), at + QPointF(13, -1));
        p.drawPath(bird);
    }
    p.setPen(QColor("#123f39"));
    p.setFont(typeface(25, QFont::Bold));
    p.drawText(22, 41, searching ? "搜索结果" : date.toString("M月d日"));
    p.setFont(typeface(13, QFont::Medium));
    p.drawText(23, 66,
               searching ? "所有日期"
                         : QLocale(QLocale::Chinese).dayName(date.dayOfWeek()) +
                               (date == QDate::currentDate() ? "  ·  今天" : ""));
}
