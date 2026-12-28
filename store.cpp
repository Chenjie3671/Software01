#include "store.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>
#include <QUuid>
#include <algorithm>

bool Event::valid() const {
    return !title.trimmed().isEmpty() && title.size() <= 100 && date.isValid() && date.year() >= 1900 &&
           date.year() <= 9999 && category >= 0 && category < 4 &&
           ((allDay() && end.isNull()) || (start.isValid() && end.isValid() && start < end));
}
QString Event::timeText() const {
    return allDay() ? "全天" : start.toString("HH:mm") + " – " + end.toString("HH:mm");
}

QString Store::load() {
    QFile file(filePath);
    if (!file.exists()) {
        events.clear();
        return {};
    }
    if (!file.open(QIODevice::ReadOnly))
        return file.errorString();
    const auto doc = QJsonDocument::fromJson(file.readAll()).object();
    const QString invalid = "数据文件格式异常，原文件已保留。";
    if (doc["version"].toInt() != 1 || !doc["events"].isArray())
        return invalid;
    QList<Event> loaded;
    QSet<QString> ids;
    for (const auto &value : doc["events"].toArray()) {
        const auto obj = value.toObject();
        Event e;
        e.id = obj["id"].toString();
        e.title = obj["title"].toString();
        e.notes = obj["notes"].toString();
        e.date = QDate::fromString(obj["date"].toString(), Qt::ISODate);
        e.category = obj["category"].toInt(-1);
        e.done = obj["done"].toBool();
        if (!obj["start"].isString() || !obj["end"].isString() || !obj["done"].isBool() ||
            !obj["notes"].isString())
            return invalid;
        const auto start = obj["start"].toString(), end = obj["end"].toString();
        if (!start.isEmpty() || !end.isEmpty()) {
            e.start = QTime::fromString(start, "HH:mm");
            e.end = QTime::fromString(end, "HH:mm");
            if (!e.start.isValid() || !e.end.isValid())
                return invalid;
        }
        if (e.id.isEmpty() || ids.contains(e.id) || !e.valid())
            return invalid;
        ids.insert(e.id);
        loaded.append(e);
    }
    events = loaded;
    return {};
}

QString Store::save(QList<Event> candidate) {
    QJsonArray rows;
    for (const auto &e : candidate) {
        rows.append(QJsonObject{{"id", e.id},
                                {"title", e.title},
                                {"date", e.date.toString(Qt::ISODate)},
                                {"notes", e.notes},
                                {"category", e.category},
                                {"done", e.done},
                                {"start", e.start.toString("HH:mm")},
                                {"end", e.end.toString("HH:mm")}});
    }
    QSaveFile file(filePath);
    const auto bytes = QJsonDocument(QJsonObject{{"version", 1}, {"events", rows}}).toJson();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        return file.errorString();
    events.swap(candidate);
    return {};
}

QString Store::put(Event e) {
    e.title = e.title.trimmed();
    if (!e.valid())
        return "请检查标题、日期和起止时间。";
    auto next = events;
    if (e.id.isEmpty()) {
        e.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        next.append(e);
    } else {
        auto it = std::find_if(next.begin(), next.end(), [&](const Event &x) { return x.id == e.id; });
        if (it == next.end())
            return "找不到这条日程。";
        *it = e;
    }
    return save(next);
}
QString Store::remove(const QString &id) {
    auto next = events;
    if (!next.removeIf([&](const Event &e) { return e.id == id; }))
        return "找不到这条日程。";
    return save(next);
}
QList<Event> Store::query(QDate from, QDate to, int category, const QString &text) const {
    QList<Event> result;
    for (const auto &e : events) {
        if ((from.isValid() && e.date < from) || (to.isValid() && e.date > to) ||
            (category >= 0 && e.category != category))
            continue;
        if (!text.isEmpty() && !e.title.contains(text, Qt::CaseInsensitive) &&
            !e.notes.contains(text, Qt::CaseInsensitive))
            continue;
        result.append(e);
    }
    std::stable_sort(result.begin(), result.end(), [](const Event &a, const Event &b) {
        if (a.date != b.date)
            return a.date < b.date;
        return a.start < b.start;
    });
    return result;
}
