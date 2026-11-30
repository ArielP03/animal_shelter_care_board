QT += core gui widgets
CONFIG += c++20
TEMPLATE = app
TARGET = animal_shelter_care_board

INCLUDEPATH += include

SOURCES += \
 src/care_board.cpp \
 src/main.cpp \
 src/care_board_file_store.cpp

HEADERS += \
 include/care_board.h \
 include/care_board_file_store.h \
 include/find_by.h