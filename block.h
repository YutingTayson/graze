#ifndef BLOCK_H
#define BLOCK_H

#include <QObject>
#include <windows.h>

class Block : public QObject
{
    Q_OBJECT

public:
    explicit Block(QObject *parent = nullptr);
    ~Block();

    bool captureGameWindow();  // Найти окно Rise of Kingdoms
    bool hideWindowControls(); // Скрыть кнопки управления
    bool showWindowControls(); // Показать кнопки обратно

    bool isCaptured() const { return m_hwnd != nullptr; }
    bool areControlsHidden() const { return m_controlsHidden; }
    QString getWindowTitle() const;

    // Новый метод для получения HWND окна
    HWND getGameWindowHandle() const { return m_hwnd; }

private:
    HWND findRiseOfKingdomsWindow();  // Поиск окна игры

    HWND m_hwnd;
    LONG_PTR m_originalStyle;
    bool m_controlsHidden;
};

#endif // BLOCK_H
