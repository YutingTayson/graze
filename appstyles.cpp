#include "appstyles.h"

QString AppStyles::buttonStyle()
{
    return QString(R"(
        QPushButton {
            background-color: rgb(31, 31, 33);
            color: rgb(255, 255, 255);
            border: none;
            text-align: center;
            font: 12pt "Manjari";
            border-radius: 20px;
        }
        QPushButton:hover {
            background-color: #CE1E1E;
        }
        QPushButton:pressed {
            background-color: #AE1818;
        }
    )");
}

QString AppStyles::loginButtonStyle()
{
    return QString(R"(
        QPushButton {
            background-color: rgb(239, 59, 59);
            color: rgb(255, 255, 255);
            border: none;
            text-align: center;
            font: 13pt "Montserrat";
            border-radius: 20px;
        }
        QPushButton:hover {
            background-color: #CE1E1E;
        }
        QPushButton:pressed {
            background-color: #AE1818;
        }
    )");
}

QString AppStyles::lineEditStyle()
{
    return QString(R"(
        QLineEdit {
            border: none;
            color: #4E5B65;
            font: 12pt "K2D";
            border-bottom: 1px solid #4E5B65;
        }
        QLineEdit::placeholder {
            color: #4E5B65;
            font: 12pt "K2D";
        }
    )");
}

QString AppStyles::logoFrameStyle()
{
    return QString(R"(
        QFrame#logo {
            background-color: #101012;
            border: none;
        }
    )");
}

QString AppStyles::logoLabelStyle()
{
    return QString(R"(
        QLabel {
            background: transparent;
        }
    )");
}

QString AppStyles::leftPanelStyle()
{
    return QString(R"(
        background-color: rgba(15, 15, 15, 0.3);
        border-radius: 17px;
    )");
}

QString AppStyles::transparentLabelStyle()
{
    return QString(R"(
        background-color: transparent;
        border: none;
        margin: 0px;
        padding: 0px;
    )");
}

QString AppStyles::settingsButtonStyle()
{
    return QString(R"(
        QPushButton {
            background-color: transparent;
            border: none;
            border-radius: 5px;
        }
        QPushButton:hover {
            background-color: rgba(255, 255, 255, 0.1);
        }
        QPushButton:pressed {
            background-color: rgba(255, 255, 255, 0.2);
        }
    )");
}

QString AppStyles::buttonLabelHoverStyle()
{
    return QString(R"(
        background-color: rgba(255, 255, 255, 0.1);
        border: none;
        margin: 0px;
        padding: 0px;
    )");
}

QString AppStyles::activeButtonStyle()
{
    return QString(R"(
        background-color: rgba(255, 0, 0, 0.3);
        border: 2px solid rgba(255, 0, 0, 0.8);
        border-radius: 5px;
        margin: 0px;
        padding: 0px;
    )");
}

QString AppStyles::errorButtonStyle()
{
    return QString(R"(
        QPushButton {
            background-color: transparent;
            border: 1px dashed rgba(255, 0, 0, 0.3);
            border-radius: 5px;
            color: rgba(255, 0, 0, 0.5);
            font-weight: bold;
        }
    )");
}

QString AppStyles::dashedButtonStyle()
{
    return QString(R"(
        background-color: transparent;
        color: rgba(255, 0, 0, 0.5);
        font-weight: bold;
        border: 1px dashed rgba(255, 0, 0, 0.3);
        margin: 0px;
        padding: 0px;
    )");
}

QString AppStyles::errorLabelStyle()
{
    return QString(R"(
        background-color: transparent;
        color: rgba(255, 0, 0, 0.5);
        font-weight: bold;
        border: 1px dashed rgba(255, 0, 0, 0.3);
        margin: 0px;
        padding: 0px;
    )");
}

QString AppStyles::transparentWindowStyle()
{
    return QString(R"(
        QMainWindow {
            background-color: transparent;
        }

        #centralwidget {
            background-color: rgba(0, 0, 0, 0);
            border: none;
        }

        /* Панели с прозрачностью 0.3 */
        QFrame#leftPanel {
            background-color: rgba(15, 15, 15, 0.3);
            border-radius: 17px;
        }

        QFrame#centerPanel {
            background-color: rgba(20, 20, 20, 0.3);
            border-radius: 17px;
        }

        QFrame#rightPanel {
            background-color: rgba(26, 26, 26, 0.3);
            border-radius: 17px;
        }

        /* 4 панель - НЕПРОЗРАЧНАЯ */
        QFrame#panel4 {
            background-color: #0F1012;
            border: 1px solid #4D4D4D;
            border-radius: 17px;
        }

        /* Панель поиска */
        QFrame#searchPanel {
            background-color: rgba(15, 15, 15, 0.7);
            border: 1px solid rgba(77, 77, 77, 0.7);
            border-radius: 11px;
        }

        QLabel#searchIcon {
            background: transparent;
            border: none;
            color: #888888;
            font-size: 14px;
        }

        QLineEdit#searchInput {
            background: transparent;
            border: none;
            color: #AAAAAA;
            font-size: 14px;
            padding: 0px;
            margin: 0px;
        }

        /* Разделители */
        QFrame#divider1 {
            background-color: rgba(77, 77, 77, 0.3);
        }

        QFrame#divider2 {
            background-color: rgba(77, 77, 77, 0.3);
        }

        /* Логотип */
        QFrame#logo1 {
            background-color: transparent;
        }
    )");
}

QString AppStyles::centerPanelStyle()
{
    return QString(R"(
        background-color: rgba(20, 20, 20, 0.3);
        border-radius: 17px;
    )");
}

QString AppStyles::rightPanelStyle()
{
    return QString(R"(
        background-color: rgba(26, 26, 26, 0.3);
        border-radius: 17px;
    )");
}

QString AppStyles::divider1Style()
{
    return QString(R"(
        background-color: rgba(77, 77, 77, 0.3);
    )");
}

QString AppStyles::divider2Style()
{
    return QString(R"(
        background-color: rgba(77, 77, 77, 0.3);
    )");
}

// ДОБАВЬТЕ ЭТОТ НОВЫЙ МЕТОД ДЛЯ woodbutton
QString AppStyles::woodButtonStyle()
{
    return QString(R"(
        QPushButton#woodbutton {
            background-color: #351717;
            border-radius: 11px;
            border: none;
            margin: 0px;
            padding: 0px;
        }
    )");
}
