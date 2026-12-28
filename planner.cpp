#include "planner.h"
#include "artwork.h"
#include <QtWidgets>
#include <functional>

namespace {
const QStringList types = {"工作", "学习", "生活", "健康"};
const QColor ink("#1d3535"), muted("#728684"), teal("#107f72"), border("#e1eae7");
const QColor dots[] = {QColor("#2187c7"), QColor("#8b70d3"), QColor("#e59139"), QColor("#24a184")};
const QColor fills[] = {QColor("#e6f3ff"), QColor("#f0ebfc"), QColor("#fff1dd"), QColor("#def5ed")};
const QColor accents[] = {QColor("#206a9c"), QColor("#7453b1"), QColor("#ab641e"), QColor("#16806c")};
const QDate firstDay(1900, 1, 1), lastDay(9999, 12, 31);
QString elide(const QPainter &p, const QString &text, int width) {
    return p.fontMetrics().elidedText(text, Qt::ElideRight, qMax(0, width));
}
QLabel *label(const QString &text, int size = 14, QFont::Weight weight = QFont::Normal,
              QColor color = ink) {
    auto *l = new QLabel(text);
    l->setFont(typeface(size, weight));
    l->setTextFormat(Qt::PlainText);
    l->setStyleSheet("color:" + color.name() + ";background:transparent;");
    return l;
}
QPushButton *button(const QString &text, const QString &role = "normal", int height = 36) {
    auto *b = new QPushButton(text);
    b->setProperty("role", role);
    b->setFixedHeight(height);
    b->setCursor(Qt::PointingHandCursor);
    b->setAutoDefault(false);
    return b;
}
QPushButton *addButton(const QString &text) {
    auto *b = button(text, "primary", 40);
    b->setIcon(symbol("plus", Qt::white));
    b->setIconSize({20, 20});
    return b;
}
QFrame *card() {
    auto *f = new QFrame;
    f->setObjectName("card");
    return f;
}
QFrame *rule() {
    auto *line = new QFrame;
    line->setFixedHeight(1);
    line->setStyleSheet("background:#e8efed;");
    return line;
}
void shortcuts(QWidget *host, const QKeySequence &key, std::function<void()> action) {
    auto *s = new QShortcut(key, host);
    QObject::connect(s, &QShortcut::activated, host, std::move(action));
}
} // namespace

void setupTheme() {
    QLocale::setDefault(QLocale(QLocale::Chinese, QLocale::China));
    QApplication::setStyle("Fusion");
    QFont f;
    f.setFamilies(
        {"Microsoft YaHei UI", "Microsoft YaHei", "Noto Sans CJK SC", "PingFang SC", "sans-serif"});
    f.setPixelSize(14);
    QApplication::setFont(f);
    QApplication::setWindowIcon(symbol("logo"));
    QPalette palette = QApplication::style()->standardPalette();
    palette.setColor(QPalette::Window, Qt::white);
    palette.setColor(QPalette::WindowText, ink);
    palette.setColor(QPalette::Base, Qt::white);
    palette.setColor(QPalette::Text, ink);
    palette.setColor(QPalette::Highlight, teal);
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::PlaceholderText, QColor("#889996"));
    QApplication::setPalette(palette);
    qApp->setStyleSheet(R"(
        QMainWindow, QWidget#surface { background:#f2f6f5; }
        QFrame#card { background:white; border:1px solid #dfe9e6; border-radius:17px; }
        QFrame#top { background:white; border-bottom:1px solid #dfe9e6; }
        QPushButton { color:#284744; border:1px solid #d7e3df; background:white;
            border-radius:9px; padding:0 13px; font-size:14px; }
        QPushButton:hover { background:#edf7f4; border-color:#93c4b8; }
        QPushButton:pressed { background:#d8eee8; }
        QPushButton:focus { border:1px solid #36a795; }
        QPushButton[role="primary"] { background:#107f72; color:white; border:none; font-weight:600; padding:0 18px; }
        QPushButton[role="primary"]:hover {background:#0b6d62;}
        QPushButton[role="primary"]:pressed {background:#08594f;}
        QPushButton[role="arrow"] { padding:0; }
        QPushButton[role="chip"] { padding:0 11px; border:1px solid transparent; font-size:13px; color:#4e6763; }
        QPushButton[role="chip"]:checked { color:#0e7769; background:#e1f3ed; font-weight:600; }
        QPushButton[role="chip"]:hover {border-color:#b4d8cf;}
        QPushButton[role="delete"] { color:#bc4444; border:none; }
        QPushButton[role="delete"]:hover {background:#ffecec;}
        QLineEdit, QAbstractSpinBox, QPlainTextEdit { background:#f8faf9; color:#203e39;
            border:1px solid #dbe5e1; border-radius:9px; padding:7px 10px; selection-background-color:#157e72; }
        QLineEdit:focus,QAbstractSpinBox:focus,QPlainTextEdit:focus { border-color:#2b9a8b; background:white; }
        QAbstractSpinBox:disabled {color:#b4c3bf;}
        QScrollArea {border:none;background:white;}
        QScrollBar:vertical {width:6px; background:transparent; margin:0;}
        QScrollBar::handle:vertical {border-radius:3px; background:#c9dcd7;min-height:22px;}
        QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical {height:0;}
        QProgressBar {border:none;background:#e6eeeb;border-radius:3px;}
        QProgressBar::chunk {background:#1b9884;border-radius:3px;}
        QToolTip { color:white; background:#214842; border:none; padding:5px; }
    )");
}

class MonthGrid : public QWidget {
  public:
    MonthGrid() {
        setMouseTracking(true);
        setFocusPolicy(Qt::StrongFocus);
        setCursor(Qt::PointingHandCursor);
        setAccessibleName("月历，方向键切换日期，回车新建日程");
        setObjectName("monthGrid");
    }
    std::function<void(QDate)> choose;
    std::function<void()> create;
    QDate day, begin, hover;
    int rows = 5;
    QHash<QDate, QList<Event>> items;
    void setMonth(QDate d, const QList<Event> &events) {
        day = d;
        const QDate first(d.year(), d.month(), 1);
        begin = first.addDays(1 - first.dayOfWeek());
        rows = qMax(5, (first.dayOfWeek() - 1 + first.daysInMonth() + 6) / 7);
        items.clear();
        for (const auto &e : events)
            items[e.date].append(e);
        update();
    }

  protected:
    static constexpr int head = 39;
    QRect cell(int index) const {
        int col = index % 7, row = index / 7;
        return QRect(
            QPoint(col * width() / 7, head + row * (height() - head) / rows),
            QPoint((col + 1) * width() / 7 - 1, head + (row + 1) * (height() - head) / rows - 1));
    }
    QDate hit(QPoint pt) const {
        if (pt.y() < head || !rect().contains(pt))
            return {};
        for (int i = 0; i < rows * 7; i++)
            if (cell(i).contains(pt))
                return begin.addDays(i);
        return {};
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        const auto d = hit(e->pos());
        if (d == hover)
            return;
        hover = d;
        update();
        QStringList lines;
        for (const auto &a : items.value(d))
            lines << (a.timeText() + "  " + a.title).toHtmlEscaped();
        setToolTip(lines.isEmpty() ? QString() : "<p>" + lines.join("<br>") + "</p>");
    }
    void leaveEvent(QEvent *) override {
        hover = {};
        update();
    }
    void mousePressEvent(QMouseEvent *e) override {
        auto d = hit(e->pos());
        if (e->button() == Qt::LeftButton && d >= firstDay && d <= lastDay)
            choose(d);
    }
    void mouseDoubleClickEvent(QMouseEvent *e) override {
        if (e->button() == Qt::LeftButton && hit(e->pos()) == day)
            create();
    }
    void keyPressEvent(QKeyEvent *e) override {
        switch (e->key()) {
        case Qt::Key_Left:
            choose(day.addDays(-1));
            break;
        case Qt::Key_Right:
            choose(day.addDays(1));
            break;
        case Qt::Key_Down:
            choose(day.addDays(7));
            break;
        case Qt::Key_Up:
            choose(day.addDays(-7));
            break;
        case Qt::Key_Return:
        case Qt::Key_Enter:
            create();
            break;
        default:
            QWidget::keyPressEvent(e);
        }
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor("#f4f8f7"));
        p.drawRoundedRect(QRect(0, 0, width(), head + 8), 9, 9);
        p.setFont(typeface(13, QFont::Medium));
        for (int i = 0; i < 7; i++) {
            auto r = cell(i);
            p.setPen(i > 4 ? teal : muted);
            p.drawText(QRect(r.x(), 0, r.width(), head), Qt::AlignCenter,
                       "周" + QString("一二三四五六日").mid(i, 1));
        }
        for (int i = 0; i < rows * 7; i++) {
            auto d = begin.addDays(i);
            const QRect r = cell(i);
            const bool outside = d.month() != day.month(), today = d == QDate::currentDate();
            p.fillRect(r, d == day     ? QColor("#ecf8f4")
                          : d == hover ? QColor("#f0f7f5")
                          : i % 7 >= 5 ? QColor("#f9fcfb")
                                       : QColor(Qt::white));
            p.setPen(border);
            p.drawLine(r.topLeft(), r.topRight());
            p.drawLine(r.topLeft(), r.bottomLeft());
            if (i % 7 == 6)
                p.drawLine(r.topRight(), r.bottomRight());
            if (i / 7 == rows - 1)
                p.drawLine(r.bottomLeft(), r.bottomRight());
            if (d < firstDay || d > lastDay)
                continue;
            const QRect number(r.x() + 6, r.y() + 5, 27, 27);
            if (today) {
                p.setPen(Qt::NoPen);
                p.setBrush(teal);
                p.drawEllipse(number);
            }
            p.setFont(typeface(14, d == day || today ? QFont::Bold : QFont::Medium));
            p.setPen(today ? QColor(Qt::white) : outside ? QColor("#b2c2bf") : i % 7 >= 5 ? teal : ink);
            p.drawText(number, Qt::AlignCenter, QString::number(d.day()));
            if (today && r.width() > 72 && items.value(d).size() <= (r.height() - 37) / 23) {
                p.setPen(teal);
                p.setFont(typeface(11));
                p.drawText(r.adjusted(0, 10, -10, 0), Qt::AlignRight | Qt::AlignTop, "今天");
            }
            const auto list = items.value(d);
            int capacity = qMax(1, (r.height() - 37) / 23);
            const int shown = qMin(int(list.size()), capacity);
            if (list.size() > shown) {
                p.setFont(typeface(11));
                p.setPen(muted);
                p.drawText(r.adjusted(0, 10, -8, 0), Qt::AlignTop | Qt::AlignRight,
                           QString("+%1").arg(list.size() - shown));
            }
            for (int n = 0; n < shown; n++) {
                auto &e = list[n];
                QRect pill(r.x() + 5, r.y() + qMin(35, r.height() - 23) + n * 23, r.width() - 10, 20);
                p.setPen(Qt::NoPen);
                p.setBrush(e.done ? QColor("#edf1f0") : fills[e.category]);
                p.drawRoundedRect(pill, 5, 5);
                p.setBrush(e.done ? muted : dots[e.category]);
                p.drawEllipse(QPointF(pill.left() + 7, pill.center().y() + .5), 2.6, 2.6);
                auto font = typeface(12);
                font.setStrikeOut(e.done);
                p.setFont(font);
                p.setPen(e.done ? muted : accents[e.category]);
                p.drawText(pill.adjusted(14, 0, -3, 0), Qt::AlignVCenter | Qt::AlignLeft,
                           elide(p, e.title, pill.width() - 17));
            }
        }
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(teal, 2));
        p.drawRoundedRect(cell(int(begin.daysTo(day))).adjusted(1, 1, -1, -1), 8, 8);
    }
};

class EventRow : public QAbstractButton {
  public:
    Event item;
    bool showDate;
    QToolButton *check;
    EventRow(Event e, bool dates) : item(e), showDate(dates) {
        setObjectName("eventRow");
        setAccessibleName(e.title + "，" + e.timeText());
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setFixedHeight(e.notes.isEmpty() ? 80 : 101);
        setCursor(Qt::PointingHandCursor);
        setToolTip(Qt::convertFromPlainText(e.title + "\n" + e.notes + "\n点击编辑"));
        check = new QToolButton(this);
        check->setObjectName("toggleDone");
        check->setGeometry(7, 15, 28, 28);
        check->setCursor(Qt::PointingHandCursor);
        check->setToolTip(e.done ? "标为未完成" : "标为已完成");
        check->setAccessibleName(check->toolTip());
        check->setIconSize({15, 15});
        check->setStyleSheet("QToolButton{border:none;background:transparent;}");
        if (e.done)
            check->setIcon(symbol("check", Qt::white));
    }

  protected:
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        if (underMouse() || hasFocus()) {
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#f5f9f8"));
            p.drawRoundedRect(rect(), 8, 8);
        }
        p.setPen(QPen(item.done ? teal : QColor("#abc1bb"), 1.6));
        p.setBrush(item.done ? teal : QColor(Qt::white));
        p.drawEllipse(QPointF(21, 29), 9, 9);
        auto f = typeface(15, QFont::DemiBold);
        f.setStrikeOut(item.done);
        p.setFont(f);
        p.setPen(item.done ? muted : ink);
        p.drawText(42, 34, elide(p, item.title, width() - 108));
        QRect badge(width() - 55, 18, 44, 22);
        p.setPen(Qt::NoPen);
        p.setBrush(fills[item.category]);
        p.drawRoundedRect(badge, 6, 6);
        p.setPen(accents[item.category]);
        p.setFont(typeface(12));
        p.drawText(badge, Qt::AlignCenter, types[item.category]);
        p.setPen(muted);
        p.setFont(typeface(13));
        p.drawText(42, 57,
                   (showDate ? item.date.toString("yyyy/MM/dd  ·  ") : QString()) + item.timeText());
        if (!item.notes.isEmpty())
            p.drawText(42, 79, elide(p, QString(item.notes).simplified(), width() - 54));
        p.setPen(border);
        p.drawLine(10, height() - 1, width() - 10, height() - 1);
    }
};

Planner::Planner(Store &data) : store(data) {
    setWindowTitle("晴序日程");
    setMinimumSize(960, 620);
    resize(1220, 800);
    if (screen())
        resize(size().boundedTo(screen()->availableGeometry().size() - QSize(40, 70)));
    auto *surface = new QWidget;
    surface->setObjectName("surface");
    setCentralWidget(surface);
    auto *root = new QVBoxLayout(surface);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    auto *top = new QFrame;
    top->setObjectName("top");
    top->setFixedHeight(78);
    root->addWidget(top);
    auto *bar = new QHBoxLayout(top);
    bar->setContentsMargins(28, 0, 28, 0);
    bar->setSpacing(12);
    auto *logo = label("");
    logo->setPixmap(symbol("logo").pixmap(38, 38));
    bar->addWidget(logo);
    bar->addWidget(label("晴序日程", 21, QFont::Bold));
    bar->addStretch();
    search = new QLineEdit;
    search->setObjectName("search");
    search->setPlaceholderText("搜索日程、备注");
    search->setFixedSize(230, 40);
    search->setClearButtonEnabled(true);
    search->setToolTip("搜索所有日期  Ctrl+F");
    search->addAction(symbol("search", muted), QLineEdit::LeadingPosition);
    bar->addWidget(search);
    auto *add = addButton(" 新建日程");
    add->setObjectName("newEvent");
    add->setToolTip("Ctrl+N");
    bar->addWidget(add);
    auto *body = new QHBoxLayout;
    body->setContentsMargins(24, 22, 24, 24);
    body->setSpacing(18);
    root->addLayout(body, 1);
    auto *left = card();
    body->addWidget(left, 7);
    auto *calendar = new QVBoxLayout(left);
    calendar->setContentsMargins(20, 19, 20, 14);
    calendar->setSpacing(12);
    auto *nav = new QHBoxLayout;
    nav->setSpacing(8);
    calendar->addLayout(nav);
    month = label("", 23, QFont::Bold);
    month->setObjectName("month");
    nav->addWidget(month);
    auto *picker = button("", "arrow", 30);
    picker->setFixedWidth(30);
    picker->setIcon(symbol("down"));
    picker->setToolTip("跳转到指定日期");
    picker->setAccessibleName(picker->toolTip());
    nav->addWidget(picker);
    nav->addStretch();
    auto *today = button("今天");
    today->setObjectName("today");
    nav->addWidget(today);
    auto arrow = [&](int diff) {
        auto *b = button("", "arrow");
        b->setFixedWidth(36);
        b->setIconSize({20, 20});
        b->setIcon(symbol(diff > 0 ? "right" : "left"));
        b->setObjectName(diff > 0 ? "nextMonth" : "prevMonth");
        b->setToolTip(diff > 0 ? "下个月" : "上个月");
        b->setAccessibleName(b->toolTip());
        nav->addWidget(b);
        connect(b, &QPushButton::clicked, this, [this, diff] { selectDay(selected.addMonths(diff)); });
    };
    arrow(-1);
    arrow(1);
    grid = new MonthGrid;
    calendar->addWidget(grid, 1);
    grid->choose = [this](QDate d) { selectDay(d); };
    grid->create = [this] { edit(); };
    auto *legend = new QHBoxLayout;
    legend->setSpacing(3);
    calendar->addLayout(legend);
    filters = new QButtonGroup(this);
    for (int i = 0; i < 5; i++) {
        auto *b = button(i ? types[i - 1] : "全部", "chip", 32);
        b->setCheckable(true);
        b->setObjectName("filter" + QString::number(i));
        if (i) {
            b->setIcon(symbol("dot", dots[i - 1]));
            b->setIconSize({15, 15});
        }
        filters->addButton(b, i);
        legend->addWidget(b);
        if (!i)
            b->setChecked(true);
    }
    legend->addStretch();
    summary = label("", 12, QFont::Normal, muted);
    legend->addWidget(summary);
    auto *right = card();
    right->setMinimumWidth(300);
    right->setMaximumWidth(440);
    body->addWidget(right, 3);
    auto *panel = new QVBoxLayout(right);
    panel->setContentsMargins(1, 1, 1, 1);
    panel->setSpacing(0);
    banner = new Landscape;
    panel->addWidget(banner);
    auto *content = new QVBoxLayout;
    panel->addLayout(content, 1);
    content->setContentsMargins(14, 18, 14, 16);
    content->setSpacing(12);
    auto *headline = new QHBoxLayout;
    headline->setContentsMargins(8, 0, 8, 0);
    content->addLayout(headline);
    count = label("", 17, QFont::Bold);
    count->setObjectName("dayCount");
    headline->addWidget(count);
    headline->addStretch();
    progressText = label("", 12, QFont::Normal, muted);
    headline->addWidget(progressText);
    auto *track = new QHBoxLayout;
    track->setContentsMargins(8, 0, 8, 0);
    progress = new QProgressBar;
    progress->setTextVisible(false);
    progress->setFixedHeight(6);
    track->addWidget(progress);
    content->addLayout(track);
    scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    content->addWidget(scroll, 1);
    auto *quick = button(" 添加日程", "normal", 40);
    quick->setIcon(symbol("plus", teal));
    quick->setObjectName("quickAdd");
    quick->setStyleSheet(
        "QPushButton{border:1px dashed "
        "#9bc9bd;color:#107f72;background:#f4faf8;}QPushButton:hover{background:#e2f4ee;}");
    content->addWidget(quick);
    connect(quick, &QPushButton::clicked, this, [this] { edit(); });
    connect(add, &QPushButton::clicked, this, [this] { edit(); });
    connect(picker, &QPushButton::clicked, this, &Planner::jump);
    connect(today, &QPushButton::clicked, this, [this] { selectDay(QDate::currentDate()); });
    connect(filters, &QButtonGroup::idClicked, this, [this](int id) {
        category = id - 1;
        refresh();
    });
    connect(search, &QLineEdit::textChanged, this, [this] { refresh(); });
    shortcuts(this, QKeySequence::New, [this] { edit(); });
    shortcuts(this, QKeySequence::Find, [this] {
        search->setFocus();
        search->selectAll();
    });
    shortcuts(this, QKeySequence(Qt::Key_Escape), [this] {
        search->clear();
        grid->setFocus();
    });
    shortcuts(this, QKeySequence("Ctrl+T"), [this] { selectDay(QDate::currentDate()); });
    shortcuts(this, QKeySequence(Qt::Key_PageUp), [this] { selectDay(selected.addMonths(-1)); });
    shortcuts(this, QKeySequence(Qt::Key_PageDown), [this] { selectDay(selected.addMonths(1)); });
    auto *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this, last = QDate::currentDate()]() mutable {
        if (last != QDate::currentDate()) {
            last = QDate::currentDate();
            refresh(false);
        }
    });
    timer->start(30000);
    refresh();
    grid->setFocus();
}
void Planner::selectDay(QDate d) {
    if (d < firstDay || d > lastDay)
        return;
    selected = d;
    QSignalBlocker block(search);
    search->clear();
    refresh();
}
bool Planner::saved(const QString &error) {
    if (error.isEmpty())
        return true;
    QMessageBox::warning(this, "未能保存日程", error);
    return false;
}
void Planner::refresh(bool resetScroll) {
    const auto text = search->text().trimmed();
    const bool searching = !text.isEmpty();
    const QDate first(selected.year(), selected.month(), 1), last = first.addMonths(1).addDays(-1);
    month->setText(selected.toString("yyyy年 M月"));
    auto visible = store.query(first.addDays(-6), last.addDays(14), category, text);
    grid->setMonth(selected, visible);
    int total = std::count_if(visible.begin(), visible.end(),
                              [&](const Event &e) { return first <= e.date && e.date <= last; });
    summary->setText(QString("本月 %1 项").arg(total));
    banner->date = selected;
    banner->searching = searching;
    banner->update();
    const auto list =
        searching ? store.query({}, {}, category, text) : store.query(selected, selected, category);
    int done = std::count_if(list.begin(), list.end(), [](const Event &e) { return e.done; });
    count->setText(searching ? QString("匹配 %1 项").arg(list.size()) : "当日安排");
    progressText->setText(QString("已完成 %1 / %2").arg(done).arg(list.size()));
    progress->setValue(list.isEmpty() ? 0 : 100 * done / list.size());
    const int offset = scroll->verticalScrollBar()->value();
    if (auto *old = scroll->takeWidget()) {
        old->hide();
        old->deleteLater();
    }
    auto *page = new QWidget;
    page->setAutoFillBackground(true);
    auto *stack = new QVBoxLayout(page);
    stack->setContentsMargins(0, 0, 0, 0);
    stack->setSpacing(0);
    if (list.isEmpty()) {
        stack->addStretch();
        auto *pic = label("");
        pic->setPixmap(symbol(searching ? "search" : "calendar", QColor("#4a9f90")).pixmap(35, 35));
        pic->setAlignment(Qt::AlignCenter);
        pic->setFixedSize(68, 68);
        pic->setStyleSheet("background:#e9f6f1;border-radius:34px;");
        stack->addWidget(pic, 0, Qt::AlignHCenter);
        stack->addSpacing(14);
        stack->addWidget(label(searching        ? "没有找到相关日程"
                               : category == -1 ? "这一天还没有安排"
                                                : "此分类下暂无安排",
                               15, QFont::DemiBold),
                         0, Qt::AlignHCenter);
        stack->addSpacing(7);
        stack->addWidget(label(searching        ? "换个关键词或分类试试"
                               : category == -1 ? "双击日期，添加一条新日程"
                                                : "切换到「全部」查看其他日程",
                               12, QFont::Normal, muted),
                         0, Qt::AlignHCenter);
    } else
        for (const auto &event : list) {
            auto *row = new EventRow(event, searching);
            stack->addWidget(row);
            connect(row, &QAbstractButton::clicked, this, [this, event] { edit(event); });
            connect(row->check, &QToolButton::clicked, this, [this, event] {
                Event changed = event;
                changed.done = !event.done;
                if (saved(store.put(changed)))
                    refresh(false);
            });
        }
    stack->addStretch();
    scroll->setWidget(page);
    if (!resetScroll)
        scroll->verticalScrollBar()->setValue(offset);
}
void Planner::jump() {
    QDialog d(this);
    d.setWindowTitle("选择日期");
    auto *layout = new QVBoxLayout(&d);
    auto *cal = new QCalendarWidget;
    cal->setVerticalHeaderFormat(QCalendarWidget::NoVerticalHeader);
    cal->setDateRange(firstDay, lastDay);
    cal->setSelectedDate(selected);
    cal->setFirstDayOfWeek(Qt::Monday);
    layout->addWidget(cal);
    connect(cal, &QCalendarWidget::clicked, &d, &QDialog::accept);
    connect(cal, &QCalendarWidget::activated, &d, &QDialog::accept);
    if (d.exec() == QDialog::Accepted)
        selectDay(cal->selectedDate());
}
void Planner::edit(Event event) {
    const bool isNew = event.id.isEmpty();
    if (isNew) {
        event.date = selected;
        event.category = qMax(0, category);
        event.start = QTime(9, 0);
        event.end = QTime(10, 0);
    }
    QDialog d(this);
    d.setWindowTitle(isNew ? "新建日程" : "编辑日程");
    d.setFixedWidth(460);
    d.setObjectName("editor");
    auto *layout = new QVBoxLayout(&d);
    layout->setContentsMargins(26, 22, 26, 24);
    layout->setSpacing(12);
    layout->addWidget(label(d.windowTitle(), 21, QFont::Bold));
    layout->addSpacing(2);
    auto *title = new QLineEdit(event.title);
    title->setMaxLength(100);
    title->setPlaceholderText("日程标题");
    title->setObjectName("title");
    title->setFixedHeight(44);
    title->setFont(typeface(16, QFont::DemiBold));
    layout->addWidget(title);
    auto *dateLine = new QHBoxLayout;
    layout->addLayout(dateLine);
    dateLine->addWidget(label("日期"));
    dateLine->addSpacing(10);
    auto *date = new QDateEdit(event.date);
    date->setObjectName("date");
    date->setDateRange(firstDay, lastDay);
    date->setDisplayFormat("yyyy 年 MM 月 dd 日");
    date->setCalendarPopup(true);
    date->setStyleSheet("QDateEdit::drop-down{border:none;width:30px;}");
    date->setFixedHeight(38);
    date->calendarWidget()->setFirstDayOfWeek(Qt::Monday);
    dateLine->addWidget(date, 1);
    dateLine->addSpacing(12);
    auto *all = new QCheckBox("全天");
    all->setObjectName("allDay");
    dateLine->addWidget(all);
    auto *times = new QHBoxLayout;
    layout->addLayout(times);
    times->addWidget(label("时间"));
    times->addSpacing(10);
    auto timeBox = [&](const QString &name, QTime value) {
        auto *field = new QTimeEdit(value);
        field->setObjectName(name);
        field->setDisplayFormat("HH:mm");
        field->setFixedHeight(38);
        field->setButtonSymbols(QAbstractSpinBox::NoButtons);
        field->setAlignment(Qt::AlignCenter);
        field->setToolTip("选择小时或分钟后，可直接输入数字，或按上下方向键调整。");
        times->addWidget(field, 1);
        connect(all, &QCheckBox::toggled, field, &QWidget::setDisabled);
        return field;
    };
    auto *start = timeBox("start", event.allDay() ? QTime(9, 0) : event.start);
    times->addWidget(label(" 至 "));
    auto *end = timeBox("end", event.allDay() ? QTime(10, 0) : event.end);
    all->setChecked(event.allDay());
    connect(start, &QTimeEdit::timeChanged, &d, [end](QTime value) {
        if (end->time() <= value)
            end->setTime(value.hour() == 23 ? QTime(23, 59) : value.addSecs(3600));
    });
    auto *cats = new QHBoxLayout;
    layout->addLayout(cats);
    cats->addWidget(label("分类"));
    cats->addSpacing(6);
    auto *group = new QButtonGroup(&d);
    for (int i = 0; i < types.size(); i++) {
        auto *b = button(types[i], "chip", 33);
        b->setCheckable(true);
        b->setIcon(symbol("dot", dots[i]));
        b->setIconSize({14, 14});
        group->addButton(b, i);
        b->setChecked(i == event.category);
        cats->addWidget(b);
    }
    auto *notes = new QPlainTextEdit(event.notes);
    notes->setObjectName("notes");
    notes->setPlaceholderText("备注、地点或其他细节（选填）");
    notes->setFixedHeight(88);
    layout->addWidget(notes);
    auto *error = label("", 13, QFont::Normal, QColor("#b43939"));
    error->setObjectName("error");
    error->hide();
    layout->addWidget(error);
    layout->addWidget(rule());
    auto *actions = new QHBoxLayout;
    layout->addLayout(actions);
    if (!isNew) {
        auto *del = button("删除日程", "delete");
        del->setObjectName("deleteEvent");
        actions->addWidget(del);
        connect(del, &QPushButton::clicked, &d, [&] {
            QMessageBox box(QMessageBox::Question, "删除日程", "确定删除这条日程吗？",
                            QMessageBox::NoButton, &d);
            box.setTextFormat(Qt::PlainText);
            box.setInformativeText(event.title);
            auto *cancel = box.addButton("取消", QMessageBox::RejectRole);
            auto *remove = box.addButton("删除", QMessageBox::DestructiveRole);
            remove->setObjectName("confirmDelete");
            box.setDefaultButton(cancel);
            box.exec();
            if (box.clickedButton() == remove && saved(store.remove(event.id))) {
                d.reject();
                refresh();
            }
        });
    }
    actions->addStretch();
    auto *cancel = button("取消");
    actions->addWidget(cancel);
    connect(cancel, &QPushButton::clicked, &d, &QDialog::reject);
    auto *save = button("保存日程", "primary", 38);
    save->setObjectName("save");
    save->setDefault(true);
    actions->addWidget(save);
    connect(save, &QPushButton::clicked, &d, [&] {
        event.title = title->text().trimmed();
        event.notes = notes->toPlainText().trimmed();
        event.category = group->checkedId();
        event.date = date->date();
        event.start = all->isChecked() ? QTime() : start->time();
        event.end = all->isChecked() ? QTime() : end->time();
        if (!event.valid()) {
            error->setText(event.title.isEmpty() ? "请输入日程标题。"
                                                 : "结束时间须晚于开始时间，请在同一天内安排。");
            error->show();
            if (event.title.isEmpty())
                title->setFocus();
            else
                end->setFocus();
            return;
        }
        auto message = store.put(event);
        if (!message.isEmpty()) {
            error->setText(message);
            error->show();
            return;
        }
        d.accept();
    });
    title->setFocus();
    title->selectAll();
    if (d.exec() == QDialog::Accepted) {
        if (category != -1 && event.category != category) {
            category = -1;
            filters->button(0)->setChecked(true);
        }
        selectDay(event.date);
    }
}
