#include "block.h"
#include <QDebug>

#pragma comment(lib, "user32.lib")

Block::Block(QObject *parent)
    : QObject(parent)
    , m_hwnd(nullptr)
    , m_originalStyle(0)
    , m_controlsHidden(false)
{
}

Block::~Block()
{
    // При удалении показываем кнопки обратно
    if (m_hwnd && m_controlsHidden) {
        showWindowControls();
    }
}

HWND Block::findRiseOfKingdomsWindow()
{
    // Ищем окно по разным возможным заголовкам
    const wchar_t* possibleTitles[] = {
        L"Rise of Kingdoms",
        L"ROK",
        L"万国觉醒",  // Китайское название
        L"Rise of Kingdoms - LDPlayer",  // Эмулятор LDPlayer
        L"Rise of Kingdoms - BlueStacks", // Эмулятор BlueStacks
        nullptr
    };

    for (int i = 0; possibleTitles[i]; i++) {
        m_hwnd = FindWindowW(nullptr, possibleTitles[i]);
        if (m_hwnd && IsWindowVisible(m_hwnd)) {
            // Проверяем размер окна (игра обычно достаточно большая)
            RECT rect;
            GetWindowRect(m_hwnd, &rect);
            int width = rect.right - rect.left;
            int height = rect.bottom - rect.top;

            if (width > 800 && height > 600) {
                return m_hwnd;
            }
        }
    }

    // Если не нашли по заголовку, берем активное окно
    m_hwnd = GetForegroundWindow();
    if (m_hwnd) {
        // Проверяем, что это не наше окно
        wchar_t className[256];
        GetClassNameW(m_hwnd, className, 256);
        QString qClass = QString::fromWCharArray(className);

        if (qClass.contains("Qt", Qt::CaseInsensitive)) {
            m_hwnd = nullptr;
        }
    }

    return m_hwnd;
}

bool Block::captureGameWindow()
{
    qDebug() << "Поиск окна Rise of Kingdoms...";

    m_hwnd = findRiseOfKingdomsWindow();

    if (!m_hwnd) {
        qDebug() << "Окно игры не найдено!";
        return false;
    }

    // Получаем информацию об окне
    wchar_t title[256];
    GetWindowTextW(m_hwnd, title, 256);
    wchar_t className[256];
    GetClassNameW(m_hwnd, className, 256);

    qDebug() << "✓ Окно найдено!";
    qDebug() << "  Заголовок:" << QString::fromWCharArray(title);
    qDebug() << "  Класс:" << QString::fromWCharArray(className);
    qDebug() << "  HWND:" << QString::number((quintptr)m_hwnd, 16);

    // Сохраняем оригинальный стиль
    m_originalStyle = GetWindowLongPtr(m_hwnd, GWL_STYLE);
    m_controlsHidden = false;

    return true;
}

QString Block::getWindowTitle() const
{
    if (!m_hwnd) return "Нет окна";

    wchar_t title[256];
    GetWindowTextW(m_hwnd, title, 256);
    QString result = QString::fromWCharArray(title);

    if (result.isEmpty()) {
        result = "Rise of Kingdoms";
    }

    return result;
}

bool Block::hideWindowControls()
{
    if (!m_hwnd) {
        qDebug() << "Ошибка: окно не захвачено!";
        return false;
    }

    if (m_controlsHidden) {
        qDebug() << "Кнопки управления уже скрыты";
        return true;
    }

    qDebug() << "Скрываем кнопки управления окном...";

    // Сохраняем оригинальный стиль если еще не сохранили
    if (m_originalStyle == 0) {
        m_originalStyle = GetWindowLongPtr(m_hwnd, GWL_STYLE);
    }

    // Новый стиль без кнопок управления
    LONG_PTR newStyle = m_originalStyle;

    // Убираем кнопки:
    newStyle &= ~WS_MINIMIZEBOX;  // Кнопка "Свернуть" (-)
    newStyle &= ~WS_MAXIMIZEBOX;  // Кнопка "Развернуть" (⛶)
    newStyle &= ~WS_SYSMENU;      // Кнопка "Закрыть" (X) и системное меню

    // Применяем новый стиль
    SetWindowLongPtr(m_hwnd, GWL_STYLE, newStyle);

    // Обновляем окно
    SetWindowPos(m_hwnd, nullptr, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);

    m_controlsHidden = true;

    qDebug() << "✓ Кнопки управления скрыты!";
    qDebug() << "  Оригинальный стиль:" << QString::number(m_originalStyle, 16);
    qDebug() << "  Новый стиль:" << QString::number(newStyle, 16);

    return true;
}

bool Block::showWindowControls()
{
    if (!m_hwnd) {
        return true; // Нечего восстанавливать
    }

    if (!m_controlsHidden) {
        qDebug() << "Кнопки управления не были скрыты";
        return true;
    }

    qDebug() << "Восстанавливаем кнопки управления...";

    // Восстанавливаем оригинальный стиль
    if (m_originalStyle != 0) {
        SetWindowLongPtr(m_hwnd, GWL_STYLE, m_originalStyle);
    }

    // Обновляем окно
    SetWindowPos(m_hwnd, nullptr, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);

    // Разблокируем системное меню
    HMENU hMenu = GetSystemMenu(m_hwnd, FALSE);
    if (hMenu) {
        EnableMenuItem(hMenu, SC_CLOSE, MF_BYCOMMAND | MF_ENABLED);
        EnableMenuItem(hMenu, SC_MINIMIZE, MF_BYCOMMAND | MF_ENABLED);
        EnableMenuItem(hMenu, SC_MAXIMIZE, MF_BYCOMMAND | MF_ENABLED);
    }

    m_controlsHidden = false;

    qDebug() << "✓ Кнопки управления восстановлены!";

    return true;
}
