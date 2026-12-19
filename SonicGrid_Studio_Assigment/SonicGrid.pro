# SonicGrid - a step-sequencer music studio built with Qt Widgets + Qt Multimedia.
# Open this file in Qt Creator, pick a Desktop Qt 6 kit, then Build and Run.
QT       += core gui widgets multimedia
CONFIG   += c++17
TEMPLATE  = app
TARGET    = SonicGrid

SOURCES += \
    src/main.cpp \
    src/StringVoice.cpp \
    src/Scale.cpp \
    src/Sequencer.cpp \
    src/AudioEngine.cpp \
    src/Theme.cpp \
    src/GridWidget.cpp \
    src/MainWindow.cpp \
    src/SelfTest.cpp \
    src/History.cpp \
    src/Presets.cpp \
    src/AssignmentQA.cpp

HEADERS += \
    src/StringVoice.h \
    src/Scale.h \
    src/Sequencer.h \
    src/AudioEngine.h \
    src/Theme.h \
    src/GridWidget.h \
    src/MainWindow.h \
    src/SelfTest.h \
    src/History.h \
    src/Presets.h \
    src/AssignmentQA.h
