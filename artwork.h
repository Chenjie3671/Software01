#pragma once
#include <QIcon>
#include <QWidget>
#include <QDate>

QIcon symbol(const QString &name, const QColor &color = QColor("#3d605d"));
QFont typeface(int pixels, QFont::Weight weight = QFont::Normal);
class Landscape : public QWidget {
  public:
    explicit Landscape(QWidget *parent = nullptr) : QWidget(parent) { setFixedHeight(154); }
    QDate date;
    bool searching = false;

  protected:
    void paintEvent(QPaintEvent *) override;
};
