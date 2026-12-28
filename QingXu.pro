QT += widgets
CONFIG += c++17
TEMPLATE = app
TARGET = QingXu
SOURCES += main.cpp planner.cpp store.cpp artwork.cpp
HEADERS += planner.h store.h artwork.h
win32:RC_ICONS = qingxu.ico
msvc:QMAKE_CXXFLAGS += /utf-8
contains(CONFIG, planner_tests) {
    QT += testlib
    TARGET = PlannerTests
    CONFIG += console
    SOURCES -= main.cpp
    SOURCES += tests.cpp
}
