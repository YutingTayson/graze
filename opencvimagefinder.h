#ifndef IMAGEFINDER_H
#define IMAGEFINDER_H

#include <QObject>
#include <QImage>
#include <QTimer>
#include <QScreen>
#include <QCursor>
#include <Windows.h>

class ImageFinder : public QObject
{
    Q_OBJECT

public:
    explicit ImageFinder(QObject *parent = nullptr);

    // Начать поиск изображения в окне
    void startSearch(HWND targetWindow, const QString &imagePath,
                     int searchInterval = 500, double similarityThreshold = 0.95);

    // Остановить поиск
    void stopSearch();

    // Проверить, идёт ли поиск
    bool isSearching() const { return m_searchTimer->isActive(); }

    // Сделать клик по координатам (относительно окна)
    static void clickAt(HWND hwnd, int x, int y);

    // Сделать клик по абсолютным координатам экрана
    static void clickAtGlobal(int x, int y);

signals:
    // Сигнал когда изображение найдено и клик сделан
    void imageFoundAndClicked();

    // Сигнал при ошибке
    void searchError(const QString &error);

private slots:
    void performSearch();

private:
    // Поиск изображения на скриншоте
    QPoint findImageOnScreenshot(const QImage &screenshot, const QImage &templateImage,
                                 double similarityThreshold);

    // Расчёт сходства двух областей
    double calculateSimilarity(const QImage &source, const QImage &templateImg,
                               int startX, int startY);

    // Получить скриншот окна
    QImage captureWindow(HWND hwnd);

    // Привести координаты окна к абсолютным
    QPoint windowToScreen(HWND hwnd, const QPoint &windowPoint);

    HWND m_targetWindow;
    QImage m_templateImage;
    QTimer *m_searchTimer;
    double m_similarityThreshold;
    int m_searchCount;
};

#endif // IMAGEFINDER_H
