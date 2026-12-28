#pragma once
#include <QDate>
#include <QList>
#include <QString>
#include <QTime>

struct Event {
    QString id, title, notes;
    QDate date;
    QTime start, end;
    int category = 0;
    bool done = false;
    bool allDay() const { return start.isNull(); }
    bool valid() const;
    QString timeText() const;
};

class Store {
  public:
    explicit Store(const QString &path) : filePath(path) {}
    QString load();
    QString put(Event e);
    QString remove(const QString &id);
    QList<Event> query(QDate from = {}, QDate to = {}, int category = -1,
                       const QString &text = {}) const;

  private:
    QString save(QList<Event> candidate);
    QString filePath;
    QList<Event> events;
};
