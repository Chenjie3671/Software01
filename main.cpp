#include "planner.h"
#include "artwork.h"
#include <QApplication>
#include <QDir>
#include <QStandardPaths>
#include <QLockFile>
#include <QMessageBox>
#include <QTranslator>
#include <QLibraryInfo>

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("QingXu");
    app.setApplicationDisplayName("晴序日程");
    setupTheme();
    QTranslator translator;
    if (translator.load("qtbase_zh_CN", QCoreApplication::applicationDirPath() + "/translations") ||
        translator.load("qtbase_zh_CN", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(&translator);
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    if (dir.isEmpty() || !QDir().mkpath(dir)) {
        QMessageBox::critical(nullptr, "晴序日程", "无法创建数据目录：" + dir);
        return 1;
    }
    QLockFile lock(dir + "/planner.lock");
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) {
        QMessageBox::information(nullptr, "晴序日程",
                                 "日程文件正在使用或无法锁定，请检查是否已经打开了晴序。\n" + dir);
        return 1;
    }
    Store store(dir + "/events.json");
    const QString error = store.load();
    if (!error.isEmpty()) {
        QMessageBox::critical(nullptr, "读取日程失败", error + "\n" + dir + "/events.json");
        return 1;
    }
    Planner window(store);
    window.show();
    return app.exec();
}
