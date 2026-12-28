#pragma once
#include "store.h"
#include <QMainWindow>
class Landscape;
class MonthGrid;
class QLineEdit;
class QLabel;
class QButtonGroup;
class QPushButton;
class QScrollArea;
class QProgressBar;

void setupTheme();
class Planner : public QMainWindow {
  public:
    explicit Planner(Store &data);

  private:
    Store &store;
    QDate selected = QDate::currentDate();
    int category = -1;
    MonthGrid *grid;
    Landscape *banner;
    QLineEdit *search;
    QLabel *month, *summary, *count, *progressText;
    QButtonGroup *filters;
    QScrollArea *scroll;
    QProgressBar *progress;
    void refresh(bool resetScroll = true);
    void selectDay(QDate date);
    void edit(Event event = {});
    void jump();
    bool saved(const QString &error);
};
