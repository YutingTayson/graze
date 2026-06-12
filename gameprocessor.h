#ifndef GAMEPROCESSOR_H
#define GAMEPROCESSOR_H

#include <QObject>
#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <QTimer>
#include <opencv2/core/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>
#include <opencv2/highgui/highgui.hpp>

#include "block.h"

class GameProcessor : public QObject
{
    Q_OBJECT

public:
    explicit GameProcessor(QObject *parent = nullptr);
    ~GameProcessor();

    // Основные методы управления
    void startProcessing();
    void stopProcessing();
    void pauseProcessing();
    void resumeProcessing();

    // Состояние
    bool isRunning() const { return m_isRunning; }
    bool isPaused() const { return m_isPaused; }

    // Настройки
    void setCaptureInterval(int milliseconds) { m_captureInterval = milliseconds; }
    void setMatchThreshold(double threshold) { m_matchThreshold = threshold; }
    void setClickDelay(int milliseconds) { m_clickDelay = milliseconds; }

    // Для отладки
    void captureDebugScreenshot();
    QPoint findTemplateOnScreen();

    // Методы для работы с блокировкой окна
    bool captureGameWindow();
    void releaseGameWindow();
    bool isWindowCaptured() const { return m_windowCaptured; } // Inline реализация

signals:
    void statusChanged(const QString &status);
    void errorOccurred(const QString &error);
    void templateFound(const QPoint &position, double confidence);
    void screenshotCaptured(const QString &filePath);
    void processingStarted();
    void processingStopped();
    void processingPaused();
    void processingResumed();
    void windowCaptured(const QString &windowTitle);
    void windowReleased();

private slots:
    void processMainLoop();
    void checkGameWindow();

private:
    // Вспомогательные классы удалены - функционал перенесен в Block

    // Основные методы
    bool initialize();
    void cleanup();

    // Работа с шаблоном
    bool loadTemplateImage();
    void unloadTemplateImage();

    // Основной цикл обработки
    void processingIteration();

    // Потокобезопасные методы
    void safeStop();
    void safePause();
    void safeResume();

    // Члены данных
    bool m_isRunning;
    bool m_isPaused;
    bool m_shouldStop;

    QThread* m_workerThread;
    QTimer* m_checkWindowTimer;

    // Работа с окнами через Block
    Block* m_block;
    bool m_windowCaptured;

    // Обработка изображений
    cv::Mat m_templateImage;
    QString m_templatePath;

    // Настройки
    int m_captureInterval;     // Интервал между скриншотами (мс)
    double m_matchThreshold;    // Порог совпадения шаблона
    int m_clickDelay;           // Задержка между кликами (мс)
    int m_maxIterations;        // 0 = бесконечно

    // Статистика
    int m_iterationCount;
    int m_foundCount;
    int m_errorCount;

    // Синхронизация
    QMutex m_mutex;
    QWaitCondition m_pauseCondition;

    // Отладка
    bool m_debugMode;
    QString m_debugOutputPath;

    // Время последней операции
    qint64 m_lastCaptureTime;
    qint64 m_lastFoundTime;
};

#endif // GAMEPROCESSOR_H
