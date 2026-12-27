TEMPLATE = app
TARGET = tictactoe_tests

QT = core gui

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

INCLUDEPATH += \
    ../include \
    ../gen/include \

FORMS += \
    ../forms/board.ui \

SOURCES += \
    main_tests.cpp \
    ../src/components/Board.cpp \
    ../src/components/Cell.cpp \
    ../src/components/Player.cpp \
    ../src/helpers/ArgumentsParser.cpp \
    ../src/helpers/BoardActionsHelper.cpp \
    ../src/helpers/BoardRowIterator.cpp \
    ../src/helpers/IBoardIterator.cpp \
    ../src/helpers/Utils.cpp \
    ../src/strategies/HumanStrategy.cpp \
    ../src/strategies/NaiveStrategy.cpp \
    ../src/strategies/UnbeatableStrategy.cpp \
    ../src/views/ConsoleView.cpp \
    ../src/views/GuiView.cpp \
    ../src/views/IView.cpp \
    ../src/views/QtBoardView.cpp \
    ../src/views/QtLabelClickable.cpp \
    ../src/GameController.cpp \
    $$files(../gen/src/*.cpp) \

HEADERS += \
    ../include/ArgumentsParser.h \
    ../include/Board.h \
    ../include/BoardActionsHelper.h \
    ../include/BoardRowIterator.h \
    ../include/Cell.h \
    ../include/CommonIncludes.h \
    ../include/GameController.h \
    ../include/HumanStrategy.h \
    ../include/IBoardIterator.h \
    ../include/IStrategy.h \
    ../include/IView.h \
    ../include/NaiveStrategy.h \
    ../include/Piece.h \
    ../include/Player.h \
    ../include/QtBoardView.h \
    ../include/QtLabelClickable.h \
    ../include/UnbeatableStrategy.h \
    ../include/Utils.h \

RESOURCES = \
    ../resources/images/images.qrc \

DESTDIR = ../gen/out
OBJECTS_DIR = ../obj
UI_DIR = ../gen/include
MOC_DIR = ../gen/src
RCC_DIR = ../gen/rcc

!CONFIG(debug, debug|release): CONFIG += release

QMAKE_CXXFLAGS += -std=c++17
QMAKE_CXXFLAGS_RELEASE += -O2
