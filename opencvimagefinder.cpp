#include "imagefinder.h"
#include <QDebug>
#include <QGuiApplication>
#include <QPainter>
#include <cmath>

#pragma comment(lib, "user32.lib")

ImageFinder::ImageFinder(QObject *parent)
    : QObject(parent)
    , m_targetWindow(nullptr)
    , m_similarityThreshold(0.95)
    , m_searchCount(0)
{
    m_searchTimer = new QTimer(this);
    m_searchTimer->setSingleShot(false);
    connect(m_searchTimer, &QTimer::timeout, this, &ImageFinder::performSearch);
}

void ImageFinder::startSearch(HWND targetWindow, const QString &imagePath,
                              int searchInterval, double similarityThreshold)
{
    if (!targetWindow || !IsWindow(targetWindow)) {
        emit searchError("Неверное окно для поиска");
        return;
    }

    // Загружаем изображение для поиска
    m_templateImage.load(imagePath);
    if (m_templateImage.isNull()) {
        emit searchError("Не удалось загрузить изображение для поиска: " + imagePath);
        return;
    }

    m_targetWindow = targetWindow;
    m_similarityThreshold = similarityThreshold;
    m_searchCount = 0;

    // Начинаем поиск с указанным интервалом
    m_searchTimer->start(searchInterval);
    qDebug() << "Поиск изображения начат, интервал:" << searchInterval << "мс";
}

void ImageFinder::stopSearch()
{
    if (m_searchTimer->isActive()) {
        m_searchTimer->stop();
        qDebug() << "Поиск изображения остановлен. Всего попыток:" << m_searchCount;
    }
}

void ImageFinder::performSearch()
{
    m_searchCount++;

    if (!m_targetWindow || !IsWindow(m_targetWindow)) {
        emit searchError("Целевое окно не найдено");
        stopSearch();
        return;
    }

    // 1. Делаем скриншот окна
    QImage screenshot = captureWindow(m_targetWindow);
    if (screenshot.isNull()) {
        qDebug() << "Не удалось сделать скриншот окна, попытка:" << m_searchCount;
        return;
    }

    // 2. Ищем изображение на скриншоте
    QPoint foundPos = findImageOnScreenshot(screenshot, m_templateImage, m_similarityThreshold);

    if (foundPos != QPoint(-1, -1)) {
        qDebug() << "Изображение найдено на позиции:" << foundPos
                 << "после" << m_searchCount << "попыток";

        // 3. Делаем клик по найденной позиции
        clickAt(m_targetWindow, foundPos.x() + m_templateImage.width() / 2,
                foundPos.y() + m_templateImage.height() / 2);

        // 4. Останавливаем поиск и отправляем сигнал
        stopSearch();
        emit imageFoundAndClicked();
    } else if (m_searchCount % 10 == 0) {
        // Логируем каждые 10 попыток
        qDebug() << "Поиск продолжается, попытка:" << m_searchCount;
    }
}

QPoint ImageFinder::findImageOnScreenshot(const QImage &screenshot,
                                          const QImage &templateImage,
                                          double similarityThreshold)
{
    if (screenshot.isNull() || templateImage.isNull()) {
        return QPoint(-1, -1);
    }

    int screenWidth = screenshot.width();
    int screenHeight = screenshot.height();
    int templateWidth = templateImage.width();
    int templateHeight = templateImage.height();

    // Если шаблон больше скриншота - невозможно найти
    if (templateWidth > screenWidth || templateHeight > screenHeight) {
        return QPoint(-1, -1);
    }

    // Проходим по всем возможным позициям
    for (int y = 0; y <= screenHeight - templateHeight; y++) {
        for (int x = 0; x <= screenWidth - templateWidth; x++) {
            double similarity = calculateSimilarity(screenshot, templateImage, x, y);

            if (similarity >= similarityThreshold) {
                return QPoint(x, y);
            }
        }
    }

    return QPoint(-1, -1);
}

double ImageFinder::calculateSimilarity(const QImage &source, const QImage &templateImg,
                                        int startX, int startY)
{
    int width = templateImg.width();
    int height = templateImg.height();
    int matchingPixels = 0;
    int totalPixels = width * height;

    // Быстрая проверка первых нескольких пикселей
    const int quickCheckCount = 10;
    int quickMatches = 0;

    for (int i = 0; i < quickCheckCount; i++) {
        int x = rand() % width;
        int y = rand() % height;

        QRgb sourcePixel = source.pixel(startX + x, startY + y);
        QRgb templatePixel = templateImg.pixel(x, y);

        if (sourcePixel == templatePixel) {
            quickMatches++;
        }
    }

    // Если быстрая проверка показывает низкое совпадение - пропускаем
    double quickSimilarity = (double)quickMatches / quickCheckCount;
    if (quickSimilarity < 0.5) {
        return 0.0;
    }

    // Полная проверка
    for (int y = 0; y < height; y++) {
        const QRgb *sourceLine = reinterpret_cast<const QRgb*>(
                                     source.scanLine(startY + y)) + startX;
        const QRgb *templateLine = reinterpret_cast<const QRgb*>(
            templateImg.scanLine(y));

        for (int x = 0; x < width; x++) {
            if (sourceLine[x] == templateLine[x]) {
                matchingPixels++;
            }
        }
    }

    return (double)matchingPixels / totalPixels;
}

QImage ImageFinder::captureWindow(HWND hwnd)
{
    if (!hwnd || !IsWindowVisible(hwnd)) {
        return QImage();
    }

    // Получаем размеры окна
    RECT rect;
    GetClientRect(hwnd, &rect);

    int width = rect.right - rect.left;
    int height = rect.bottom - rect.top;

    if (width <= 0 || height <= 0) {
        return QImage();
    }

    // Получаем QScreen для захвата
    QScreen *screen = QGuiApplication::primaryScreen();
    if (!screen) {
        return QImage();
    }

    // Получаем позицию окна на экране
    POINT topLeft = {0, 0};
    ClientToScreen(hwnd, &topLeft);

    // Делаем скриншот области окна
    QPixmap pixmap = screen->grabWindow(0,
                                        topLeft.x,
                                        topLeft.y,
                                        width,
                                        height);

    return pixmap.toImage();
}

QPoint ImageFinder::windowToScreen(HWND hwnd, const QPoint &windowPoint)
{
    POINT screenPoint = {windowPoint.x(), windowPoint.y()};
    ClientToScreen(hwnd, &screenPoint);
    return QPoint(screenPoint.x, screenPoint.y);
}

void ImageFinder::clickAt(HWND hwnd, int x, int y)
{
    // Преобразуем координаты окна в экранные
    POINT screenPoint = {x, y};
    ClientToScreen(hwnd, &screenPoint);

    clickAtGlobal(screenPoint.x, screenPoint.y);
}

void ImageFinder::clickAtGlobal(int x, int y)
{
    // Сохраняем текущую позицию курсора
    POINT originalPos;
    GetCursorPos(&originalPos);

    // Перемещаем курсор
    SetCursorPos(x, y);

    // Делаем клик
    INPUT inputDown = {0};
    inputDown.type = INPUT_MOUSE;
    inputDown.mi.dwFlags = MOUSEEVENTF_LEFTDOWN;

    INPUT inputUp = {0};
    inputUp.type = INPUT_MOUSE;
    inputUp.mi.dwFlags = MOUSEEVENTF_LEFTUP;

    SendInput(1, &inputDown, sizeof(INPUT));
    Sleep(50); // Небольшая пауза между нажатием и отпусканием
    SendInput(1, &inputUp, sizeof(INPUT));

    // Возвращаем курсор на место (опционально)
    // SetCursorPos(originalPos.x, originalPos.y);

    qDebug() << "Клик выполнен на координатах:" << x << y;
}
