#include "planner.h"
#include <QtWidgets>
#include <QTest>
#include <stdexcept>

#define CHECK(condition)                                                                               \
    do {                                                                                               \
        if (!(condition)) {                                                                            \
            qCritical() << "FAIL:" << #condition << "line" << __LINE__;                                \
            std::exit(1);                                                                              \
        }                                                                                              \
    } while (false)

template <class T> T *findWidget(QWidget *container, const char *name) {
    auto *w = container->findChild<T *>(name);
    CHECK(w);
    return w;
}
void push(QWidget *window, const char *name) {
    findWidget<QAbstractButton>(window, name)->click();
}
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    setupTheme();
    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    const auto path = tmp.filePath("events.json");
    Store store(path);
    CHECK(store.load().isEmpty());
    Event e;
    e.title = "  年度计划  ";
    e.date = QDate(2028, 2, 29);
    e.notes = "Review";
    CHECK(store.put(e).isEmpty());
    CHECK(store.query().first().title == "年度计划");
    CHECK(store.query(e.date, e.date, 0, "review").size() == 1);
    CHECK(store.query({}, {}, 1).isEmpty());
    CHECK(!Store(tmp.filePath("absent/f.json")).put(e).isEmpty());
    e.start = QTime(12, 0);
    e.end = QTime(11, 30);
    CHECK(!store.put(e).isEmpty());
    e.end = QTime(13, 0);
    CHECK(store.put(e).isEmpty());
    Store reopened(path);
    CHECK(reopened.load().isEmpty());
    CHECK(reopened.query().size() == 2);
    CHECK(reopened.query()[0].allDay());
    CHECK(reopened.query()[1].timeText() == "12:00 – 13:00");
    QFile bad(path);
    CHECK(bad.open(QIODevice::WriteOnly));
    bad.write("{broken");
    bad.close();
    CHECK(!reopened.load().isEmpty());
    CHECK(reopened.query().size() == 2);
    CHECK(bad.size() == 7);
    Store uiStore(tmp.filePath("ui.json"));
    Planner w(uiStore);
    w.resize(1220, 800);
    w.show();
    QTest::qWait(100);
    CHECK(w.grab().save("empty.png"));
    push(&w, "nextMonth");
    CHECK(findWidget<QLabel>(&w, "month")->text() ==
          QDate::currentDate().addMonths(1).toString("yyyy年 M月"));
    push(&w, "today");
    QTimer::singleShot(50, [&] {
        auto *d = QApplication::activeModalWidget();
        CHECK(d);
        push(d, "save");
        CHECK(findWidget<QLabel>(d, "error")->isVisible());
        findWidget<QLineEdit>(d, "title")->setText("设计评审");
        findWidget<QPlainTextEdit>(d, "notes")->setPlainText("二楼会议室");
        findWidget<QTimeEdit>(d, "end")->setTime(QTime(8, 0));
        push(d, "save");
        CHECK(d->isVisible());
        push(d, "allDay");
        push(d, "save");
    });
    push(&w, "newEvent");
    CHECK(uiStore.query().size() == 1);
    CHECK(uiStore.query()[0].allDay());
    QTest::qWait(40);
    push(&w, "toggleDone");
    CHECK(uiStore.query()[0].done);
    QTest::qWait(30);
    QTimer::singleShot(50, [&] {
        auto *d = QApplication::activeModalWidget();
        CHECK(d);
        findWidget<QLineEdit>(d, "title")->setText("周会");
        push(d, "allDay");
        CHECK(d->grab().save("edit.png"));
        push(d, "save");
    });
    push(&w, "eventRow");
    CHECK(uiStore.query()[0].title == "周会");
    CHECK(uiStore.query()[0].done);
    CHECK(!uiStore.query()[0].allDay());
    auto *search = findWidget<QLineEdit>(&w, "search");
    search->setText("会议室");
    CHECK(findWidget<QLabel>(&w, "dayCount")->text() == "匹配 1 项");
    push(&w, "filter2");
    CHECK(findWidget<QLabel>(&w, "dayCount")->text() == "匹配 0 项");
    push(&w, "filter0");
    search->clear();
    QTest::qWait(30);
    QTimer::singleShot(50, [&] {
        auto *d = QApplication::activeModalWidget();
        CHECK(d);
        QTimer::singleShot(40, [] { push(QApplication::activeModalWidget(), "confirmDelete"); });
        push(d, "deleteEvent");
    });
    push(&w, "eventRow");
    CHECK(uiStore.query().isEmpty());
    CHECK(uiStore.load().isEmpty());
    CHECK(uiStore.query().isEmpty());
    const auto day = QDate::currentDate();
    auto add = [&](int n, QString title, int category, int hour = 9, QString notes = {},
                   bool done = false) {
        Event row;
        row.title = title;
        row.category = category;
        row.date = QDate(day.year(), day.month(), qMin(n, day.daysInMonth()));
        row.notes = notes;
        row.done = done;
        if (hour > 0) {
            row.start = QTime(hour, 0);
            row.end = QTime(hour + 1, 0);
        }
        CHECK(uiStore.put(row).isEmpty());
    };
    add(day.day(), "晨间慢跑", 3, 7, "滨河公园 · 5 公里", true);
    add(day.day(), "产品设计评审", 0, 10, "A 栋 3 层会议室");
    add(day.day(), "阅读与笔记", 1, 20);
    add(2, "月度计划", 0);
    add(4, "瑜伽课", 3);
    add(5, "朋友聚餐", 2);
    add(7, "项目周会", 0);
    add(7, "英语口语", 1);
    add(10, "摄影课", 1);
    add(12, "周末骑行", 3);
    add(15, "方案提报", 0);
    add(17, "买鲜花", 2);
    add(19, "图书馆", 1);
    add(21, "项目周会", 0);
    add(23, "游泳训练", 3);
    add(24, "家庭晚餐", 2);
    add(29, "年终复盘", 0);
    add(31, "跨年夜", 2);
    push(&w, "today");
    QTest::qWait(80);
    CHECK(w.grab().save("preview.png"));
    w.resize(980, 670);
    QTest::qWait(50);
    CHECK(w.grab().save("compact.png"));
    qInfo() << "PASS: store, validation, reload, calendar navigation, create, toggle, edit, search, "
               "filter and delete";
    return 0;
}
