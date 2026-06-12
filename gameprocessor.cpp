#include "gameprocessor.h"

#include <QDebug>
#include <QCoreApplication>
#include <QFile>
#include <QImage>
#include <QDir>
#include <QDateTime>
#include <QElapsedTimer>
#include <QApplication>
#include <QMessageBox>
#include <QtGlobal>

// Windows includes
#include <windows.h>
#include <winuser.h>
#include <psapi.h>
#include <tlhelp32.h>
#include <shlwapi.h>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "psapi.lib")
#pragma comment(lib, "shlwapi.lib")

// ==================== КОНСТАНТЫ ====================

namespace {
const int DEFAULT_CAPTURE_INTERVAL = 2000;    // 2 секунды
const double DEFAULT_MATCH_THRESHOLD = 0.75;  // 75% уверенности
const int DEFAULT_CLICK_DELAY = 150;          // 150 мс
const int WINDOW_CHECK_INTERVAL = 5000;       // Проверка окна каждые 5 сек
}

// ==================== КОНСТРУКТОР И ДЕСТРУКТОР ====================

GameProcessor::GameProcessor(QObject *parent)
    : QObject(parent)
    , m_isRunning(false)
    , m_isPaused(false)
    , m_shouldStop(false)
    , m_workerThread(nullptr)
    , m_checkWindowTimer(nullptr)
    , m_block(new Block(this))
    , m_windowCaptured(false)
    , m_captureInterval(DEFAULT_CAPTURE_INTERVAL)
    , m_matchThreshold(DEFAULT_MATCH_THRESHOLD)
    , m_clickDelay(DEFAULT_CLICK_DELAY)
    , m_maxIterations(0)
    , m_iterationCount(0)
    , m_foundCount(0)
    , m_errorCount(0)
    , m_debugMode(false)
    , m_lastCaptureTime(0)
    , m_lastFoundTime(0)
{
    qDebug() << "GameProcessor: конструктор создан";

    // Подключаем сигналы от Block
    connect(m_block, &Block::windowCaptured, this, &GameProcessor::windowCaptured);
    connect(m_block, &Block::windowReleased, this, &GameProcessor::windowReleased);
    connect(m_block, &Block::errorOccurred, this, &GameProcessor::errorOccurred);

    // Создаём папку для отладки
    m_debugOutputPath = QCoreApplication::applicationDirPath() + "/debug";
    QDir().mkpath(m_debugOutputPath);
}

GameProcessor::~GameProcessor()
{
    qDebug() << "GameProcessor: деструктор";
    stopProcessing();
    releaseGameWindow();
    // m_block удалится автоматически как дочерний объект
}

// ==================== ОСНОВНЫЕ МЕТОДЫ УПРАВЛЕНИЯ ====================

void GameProcessor::startProcessing()
{
    if (m_isRunning) {
        qDebug() << "GameProcessor: уже запущен";
        return;
    }

    qDebug() << "GameProcessor: запуск обработки";

    // ПЕРВОЕ: Захватываем окно игры
    if (!captureGameWindow()) {
        emit errorOccurred("Не удалось захватить окно игры");
        return;
    }

    // Сбрасываем флаги
    m_shouldStop = false;
    m_isPaused = false;

    // Создаём поток
    m_workerThread = new QThread();

    // Перемещаем этот объект в поток
    this->moveToThread(m_workerThread);

    // Подключаем сигналы
    connect(m_workerThread, &QThread::started, this, &GameProcessor::processMainLoop);
    connect(m_workerThread, &QThread::finished, this, [this]() {
        qDebug() << "GameProcessor: поток завершён";
        m_workerThread->deleteLater();
        m_workerThread = nullptr;
        m_isRunning = false;
        releaseGameWindow();
    });

    // Запускаем поток
    m_workerThread->start();

    m_isRunning = true;
    emit processingStarted();
    emit statusChanged("Обработка запущена");

    // Запускаем таймер для проверки окна
    m_checkWindowTimer = new QTimer(this);
    m_checkWindowTimer->setInterval(WINDOW_CHECK_INTERVAL);
    connect(m_checkWindowTimer, &QTimer::timeout, this, &GameProcessor::checkGameWindow);
    m_checkWindowTimer->start();

    qDebug() << "GameProcessor: обработка успешно запущена";
}

void GameProcessor::stopProcessing()
{
    if (!m_isRunning) {
        return;
    }

    qDebug() << "GameProcessor: остановка обработки";

    // Устанавливаем флаг остановки
    m_shouldStop = true;

    // Останавливаем таймер
    if (m_checkWindowTimer) {
        m_checkWindowTimer->stop();
        m_checkWindowTimer->deleteLater();
        m_checkWindowTimer = nullptr;
    }

    // Останавливаем поток если он запущен
    if (m_workerThread && m_workerThread->isRunning()) {
        // Сигналим о возобновлении если был на паузе
        if (m_isPaused) {
            m_pauseCondition.wakeAll();
        }

        // Запрашиваем остановку потока
        m_workerThread->quit();

        // Ждём завершения максимум 3 секунды
        if (!m_workerThread->wait(3000)) {
            qWarning() << "GameProcessor: поток не завершился вовремя, принудительное завершение";
            m_workerThread->terminate();
            m_workerThread->wait();
        }
    }

    // Очистка
    cleanup();

    m_isRunning = false;

    emit statusChanged("Обработка остановлена");
    emit processingStopped();

    qDebug() << "GameProcessor: обработка остановлена";
}

void GameProcessor::pauseProcessing()
{
    if (!m_isRunning || m_isPaused) {
        return;
    }

    qDebug() << "GameProcessor: пауза";
    m_isPaused = true;
    emit processingPaused();
    emit statusChanged("Обработка на паузе");
}

void GameProcessor::resumeProcessing()
{
    if (!m_isRunning || !m_isPaused) {
        return;
    }

    qDebug() << "GameProcessor: возобновление";
    m_isPaused = false;
    m_pauseCondition.wakeAll();
    emit processingResumed();
    emit statusChanged("Обработка возобновлена");
}

// ==================== МЕТОДЫ РАБОТЫ С БЛОКИРОВКОЙ ОКНА ====================

bool GameProcessor::captureGameWindow()
{
    qDebug() << "GameProcessor: захват окна игры...";

    if (m_windowCaptured) {
        qDebug() << "GameProcessor: окно уже захвачено";
        return true;
    }

    if (m_block && m_block->captureGameWindow()) {
        m_windowCaptured = true;
        emit windowCaptured(m_block->getWindowTitle());
        return true;
    }

    qDebug() << "GameProcessor: не удалось захватить окно игры";
    return false;
}

void GameProcessor::releaseGameWindow()
{
    qDebug() << "GameProcessor: освобождение окна игры...";

    if (m_windowCaptured && m_block) {
        m_block->releaseGameWindow();
        m_windowCaptured = false;
        emit windowReleased();
    }
}

// ==================== ОСНОВНОЙ ЦИКЛ ОБРАБОТКИ ====================

void GameProcessor::processMainLoop()
{
    qDebug() << "GameProcessor: основной цикл начат в потоке" << QThread::currentThreadId();

    if (!initialize()) {
        emit errorOccurred("Не удалось инициализировать обработчик");
        safeStop();
        return;
    }

    QElapsedTimer iterationTimer;
    iterationTimer.start();

    m_iterationCount = 0;
    m_foundCount = 0;
    m_errorCount = 0;

    // Основной цикл обработки
    while (!m_shouldStop) {
        // Проверяем паузу
        if (m_isPaused) {
            QMutexLocker locker(&m_mutex);
            m_pauseCondition.wait(&m_mutex);

            if (m_shouldStop) {
                break;
            }
        }

        // Проверяем окно
        if (!m_windowCaptured || !m_block->isValid()) {
            emit errorOccurred("Окно игры потеряно");
            m_errorCount++;
            QThread::msleep(2000);
            continue;
        }

        // Выполняем итерацию обработки
        processingIteration();
        m_iterationCount++;

        // Пауза между итерациями
        int elapsed = iterationTimer.restart();
        int waitTime = qMax(100, m_captureInterval - elapsed);

        for (int i = 0; i < waitTime / 100 && !m_shouldStop; i++) {
            QThread::msleep(100);
        }

        // Проверяем лимит итераций
        if (m_maxIterations > 0 && m_iterationCount >= m_maxIterations) {
            qDebug() << "Достигнут лимит итераций:" << m_maxIterations;
            break;
        }
    }

    // Завершаем работу
    cleanup();

    QString stats = QString("Цикл завершён. Итераций: %1, Найдено: %2, Ошибок: %3")
                        .arg(m_iterationCount).arg(m_foundCount).arg(m_errorCount);

    emit statusChanged(stats);
    qDebug() << stats;
}

bool GameProcessor::initialize()
{
    qDebug() << "GameProcessor: инициализация";

    // Проверяем что окно захвачено
    if (!m_windowCaptured) {
        emit errorOccurred("Окно игры не захвачено");
        return false;
    }

    // Загружаем шаблон
    if (!loadTemplateImage()) {
        emit errorOccurred("Не удалось загрузить шаблон изображения");
        return false;
    }

    emit statusChanged("Инициализация завершена");
    return true;
}

void GameProcessor::processingIteration()
{
    try {
        emit statusChanged(QString("Итерация %1...").arg(m_iterationCount + 1));

        // Захватываем скриншот окна через Block
        cv::Mat screenshot;
        if (!m_block->captureClientArea(screenshot)) {
            m_errorCount++;
            emit errorOccurred("Не удалось захватить скриншот окна");
            return;
        }

        m_lastCaptureTime = QDateTime::currentMSecsSinceEpoch();

        // Сохраняем для отладки если включен режим отладки
        if (m_debugMode && !screenshot.empty()) {
            QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss_zzz");
            QString debugPath = QString("%1/screenshot_%2.png").arg(m_debugOutputPath, timestamp);
            cv::imwrite(debugPath.toStdString(), screenshot);
            emit screenshotCaptured(debugPath);
        }

        if (screenshot.empty()) {
            m_errorCount++;
            emit errorOccurred("Получен пустой скриншот");
            return;
        }

        // Проверяем что шаблон загружен
        if (m_templateImage.empty()) {
            m_errorCount++;
            emit errorOccurred("Шаблон не загружен");
            return;
        }

        // Ищем шаблон на скриншоте
        double confidence = 0.0;
        QPoint foundPos = m_block->findTemplate(m_templateImage, confidence);

        if (foundPos.x() >= 0 && foundPos.y() >= 0 && confidence >= m_matchThreshold) {
            m_foundCount++;
            m_lastFoundTime = QDateTime::currentMSecsSinceEpoch();

            qDebug() << "Найдено! Координаты:" << foundPos << "Уверенность:" << confidence;
            emit templateFound(foundPos, confidence);

            // Кликаем по найденной позиции
            if (!m_block->clickAt(foundPos.x(), foundPos.y(), m_clickDelay)) {
                m_errorCount++;
                qWarning() << "Не удалось выполнить клик";
            }

            emit statusChanged(QString("Найдено! (Уверенность: %1%)").arg(int(confidence * 100)));
        } else {
            emit statusChanged(QString("Не найдено (Уверенность: %1%)").arg(int(confidence * 100)));
        }

    } catch (const cv::Exception& e) {
        m_errorCount++;
        emit errorOccurred(QString("Ошибка OpenCV: %1").arg(e.what()));
    } catch (const std::exception& e) {
        m_errorCount++;
        emit errorOccurred(QString("Ошибка: %1").arg(e.what()));
    } catch (...) {
        m_errorCount++;
        emit errorOccurred("Неизвестная ошибка");
    }
}

void GameProcessor::cleanup()
{
    qDebug() << "GameProcessor: очистка";

    // Выгружаем шаблон
    unloadTemplateImage();

    // Освобождаем окно
    releaseGameWindow();
}

// ==================== РАБОТА С ШАБЛОНОМ ====================

bool GameProcessor::loadTemplateImage()
{
    qDebug() << "GameProcessor: загрузка шаблона...";

    // Пробуем разные пути
    QStringList possiblePaths = {
        ":/process/poisk.png",
        ":/resources/process/poisk.png",
        QCoreApplication::applicationDirPath() + "/poisk.png",
        QCoreApplication::applicationDirPath() + "/resources/poisk.png",
        QCoreApplication::applicationDirPath() + "/debug/poisk.png",
        "poisk.png"
    };

    for (const QString& path : possiblePaths) {
        qDebug() << "Проверяем путь:" << path;

        QFile file(path.startsWith(':') ? path : QCoreApplication::applicationDirPath() + "/" + path);

        if (path.startsWith(':')) {
            // Для ресурсов Qt
            if (file.exists()) {
                if (file.open(QIODevice::ReadOnly)) {
                    QByteArray data = file.readAll();
                    file.close();

                    std::vector<uchar> buffer(data.begin(), data.end());
                    m_templateImage = cv::imdecode(buffer, cv::IMREAD_COLOR);

                    if (!m_templateImage.empty()) {
                        m_templatePath = path;
                        qDebug() << "Шаблон успешно загружен из ресурсов:" << path;

                        // Сохраняем копию для отладки
                        QString debugPath = m_debugOutputPath + "/template_debug.png";
                        QFile::copy(path, debugPath);

                        return true;
                    }
                }
            }
        } else {
            // Для файловой системы
            if (file.exists()) {
                m_templateImage = cv::imread(path.toStdString(), cv::IMREAD_COLOR);

                if (!m_templateImage.empty()) {
                    m_templatePath = path;
                    qDebug() << "Шаблон успешно загружен из файла:" << path;

                    // Сохраняем копию для отладки
                    QString debugPath = m_debugOutputPath + "/template_debug.png";
                    file.copy(debugPath);

                    return true;
                }
            }
        }
    }

    qCritical() << "Не удалось загрузить шаблон ни из одного источника";

    // Создаем тестовый шаблон
    qDebug() << "Создаем тестовый шаблон...";
    m_templateImage = cv::Mat::zeros(50, 50, CV_8UC3);
    cv::rectangle(m_templateImage, cv::Point(10, 10), cv::Point(40, 40), cv::Scalar(0, 0, 255), 2);
    m_templatePath = "test_template";

    qDebug() << "Тестовый шаблон создан размером:" << m_templateImage.cols << "x" << m_templateImage.rows;
    return true;
}

void GameProcessor::unloadTemplateImage()
{
    m_templateImage.release();
    m_templatePath.clear();
}

// ==================== ВСПОМОГАТЕЛЬНЫЕ МЕТОДЫ ====================

void GameProcessor::safeStop()
{
    m_shouldStop = true;
    if (m_isPaused) {
        m_pauseCondition.wakeAll();
    }
}

void GameProcessor::safePause()
{
    m_isPaused = true;
}

void GameProcessor::safeResume()
{
    m_isPaused = false;
    m_pauseCondition.wakeAll();
}

void GameProcessor::checkGameWindow()
{
    if (!m_windowCaptured || !m_block->isValid()) {
        qDebug() << "Окно игры потеряно, пытаемся перезахватить...";

        // Освобождаем старое окно
        releaseGameWindow();

        // Пытаемся захватить снова
        if (captureGameWindow()) {
            emit statusChanged("Окно игры перезахвачено");
        } else {
            emit errorOccurred("Не удалось найти окно игры");
        }
    }
}

void GameProcessor::captureDebugScreenshot()
{
    if (!m_windowCaptured || !m_block) {
        return;
    }

    cv::Mat screenshot;
    if (m_block->captureClientArea(screenshot) && !screenshot.empty()) {
        QString timestamp = QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss_zzz");
        QString debugPath = QString("%1/debug_capture_%2.png").arg(m_debugOutputPath, timestamp);
        cv::imwrite(debugPath.toStdString(), screenshot);
        qDebug() << "Отладочный скриншот сохранён:" << debugPath;
        emit screenshotCaptured(debugPath);
    }
}

QPoint GameProcessor::findTemplateOnScreen()
{
    if (!m_windowCaptured || !m_block || m_templateImage.empty()) {
        return QPoint(-1, -1);
    }

    cv::Mat screenshot;
    if (!m_block->captureClientArea(screenshot) || screenshot.empty()) {
        return QPoint(-1, -1);
    }

    double confidence = 0.0;
    return m_block->findTemplate(m_templateImage, confidence);
}
