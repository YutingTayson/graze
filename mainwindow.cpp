#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "secondwindow.h"
#include <QLabel>
#include <QPixmap>
#include <QDebug>
#include <QLineEdit>
#include <QMessageBox>
#include <QTimer>
#include <QPainter>
#include <QCoreApplication>
#include <QRadialGradient>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
    , logoLabel(nullptr)
    , m_loginInProgress(false)
{
    ui->setupUi(this);

    // Устанавливаем заголовок окна
    setWindowTitle("Graze - Авторизация");

    // Настраиваем логотип
    if (ui->logo) {
        logoLabel = new QLabel(ui->logo);
        setLogoImage(":/resources/icons/logo.png");
        logoLabel->setAlignment(Qt::AlignCenter);
        logoLabel->setGeometry(0, 0, ui->logo->width(), ui->logo->height());
    } else {
        qDebug() << "QFrame 'logo' не найден!";
    }

    // Подключаем сигнал кнопки входа к слоту
    connect(ui->login_button, &QPushButton::clicked, this, &MainWindow::on_login_button_clicked);

    // Связываем кнопки с функциями
    connect(ui->setting_button, &QPushButton::clicked, []() {
        QMessageBox::information(nullptr, "Тех. поддержка",
                                 "Для связи с технической поддержкой:\n"
                                 "Email: support@grazeapp.com\n"
                                 "Telegram: @graze_support");
    });

    connect(ui->language_button, &QPushButton::clicked, []() {
        QMessageBox::information(nullptr, "Смена языка",
                                 "Смена языка будет доступна в следующей версии.");
    });

    // Обработка клика на "проблемы с входом"
    ui->label->setCursor(Qt::PointingHandCursor);
    connect(ui->label, &QLabel::linkActivated, []() {
        QMessageBox::information(nullptr, "Проблемы с входом",
                                 "Если возникли проблемы с входом:\n"
                                 "1. Проверьте правильность логина и пароля\n"
                                 "2. Убедитесь что интернет соединение активно\n"
                                 "3. Если проблема сохраняется, обратитесь в тех. поддержку");
    });

    qDebug() << "=== MainWindow СОЗДАН ===";
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::setLogoImage(const QString &imagePath)
{
    if (logoLabel) {
        // Пробуем загрузить логотип
        QPixmap pixmap;
        bool loaded = false;

        // Пробуем разные пути
        QStringList possiblePaths = {
            ":/resources/icons/logo.png",
            ":/icons/logo.png",
            ":/logo.png",
            QCoreApplication::applicationDirPath() + "/resources/icons/logo.png",
            QCoreApplication::applicationDirPath() + "/logo.png",
            "logo.png"
        };

        for (const QString& path : possiblePaths) {
            qDebug() << "Пробуем загрузить логотип из:" << path;
            if (pixmap.load(path)) {
                qDebug() << "Логотип загружен из:" << path << "размер:" << pixmap.size();
                loaded = true;
                break;
            }
        }

        if (!loaded) {
            qDebug() << "Логотип не найден, создаем программно";
            createLogoProgrammatically();
            return;
        }

        // Оптимальный размер для логотипа
        QSize logoSize(200, 200);

        // Проверяем размер оригинального изображения
        if (pixmap.width() < logoSize.width() || pixmap.height() < logoSize.height()) {
            qDebug() << "Логотип слишком маленький, создаем программно";
            createLogoProgrammatically();
            return;
        }

        // Масштабируем с высоким качеством
        QPixmap scaledPixmap = pixmap.scaled(
            logoSize,
            Qt::KeepAspectRatio,
            Qt::SmoothTransformation
            );

        // Устанавливаем пиксельное соотношение
        scaledPixmap.setDevicePixelRatio(1.0);

        // Применяем логотип
        logoLabel->setPixmap(scaledPixmap);
        logoLabel->setAlignment(Qt::AlignCenter);

        qDebug() << "Логотип установлен, размер:" << scaledPixmap.size();
    }
}

void MainWindow::createLogoProgrammatically()
{
    if (!logoLabel) return;

    int width = 200;
    int height = 200;

    QPixmap logoPixmap(width, height);
    logoPixmap.fill(Qt::transparent);

    QPainter painter(&logoPixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    // Фон - темный круг с градиентом
    QRadialGradient gradient(width/2, height/2, width/2);
    gradient.setColorAt(0, QColor(239, 59, 59));
    gradient.setColorAt(1, QColor(206, 30, 30));

    painter.setBrush(QBrush(gradient));
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(10, 10, width-20, height-20);

    // Белая обводка
    painter.setPen(QPen(Qt::white, 3));
    painter.setBrush(Qt::NoBrush);
    painter.drawEllipse(10, 10, width-20, height-20);

    // Буква G
    painter.setPen(QPen(Qt::white, 8));
    QFont font("Arial", 70, QFont::Bold);
    painter.setFont(font);

    // Центрируем текст
    QRect textRect(0, 0, width, height);
    painter.drawText(textRect, Qt::AlignCenter, "G");

    // Устанавливаем логотип
    logoLabel->setPixmap(logoPixmap);
    logoLabel->setAlignment(Qt::AlignCenter);

    qDebug() << "Программный логотип создан";
}

void MainWindow::on_login_button_clicked()
{
    qDebug() << "=== КНОПКА ВОЙТИ НАЖАТА ===";

    // Защита от двойного клика
    if (m_loginInProgress) {
        qDebug() << "Вход уже выполняется, игнорируем повторный клик";
        return;
    }

    m_loginInProgress = true;

    // Отключаем кнопку на время обработки
    ui->login_button->setEnabled(false);
    ui->login_button->setText("Загрузка...");

    // Используем таймер для асинхронной обработки
    QTimer::singleShot(100, this, [this]() {
        processLogin();
    });
}

void MainWindow::processLogin()
{
    qDebug() << "=== АВТОРИЗАЦИЯ ===";

    // Восстанавливаем кнопку
    ui->login_button->setEnabled(true);
    ui->login_button->setText("Войти");

    // Проверяем поля (упрощенная проверка)
    QString username = ui->line_1->text().trimmed();
    QString password = ui->line_2->text().trimmed();

    if (username.isEmpty() || password.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Заполните все поля!");
        m_loginInProgress = false;
        return;
    }

    // Демо-авторизация (в реальном приложении здесь будет проверка)
    if (username == "test" && password == "test") {
        qDebug() << "Тестовый вход выполнен";
    } else if (username == "admin" && password == "admin") {
        qDebug() << "Админ вход выполнен";
    } else {
        // Принимаем любые данные для демо
        qDebug() << "Вход выполнен:" << username;
    }

    // Создаём второе окно
    SecondWindow *secondWindow = new SecondWindow();
    qDebug() << "SecondWindow создан, указатель:" << secondWindow;

    // Проверяем, создалось ли окно
    if (!secondWindow) {
        qDebug() << "ОШИБКА: Не удалось создать SecondWindow!";
        m_loginInProgress = false;
        return;
    }

    // Устанавливаем атрибут для автоматического удаления при закрытии
    secondWindow->setAttribute(Qt::WA_DeleteOnClose);

    // Скрываем текущее окно
    this->hide();

    // Подключаем сигнал закрытия второго окна
    connect(secondWindow, &SecondWindow::destroyed, this, [this]() {
        qDebug() << "=== SecondWindow УНИЧТОЖЕНО ===";
        // Когда второе окно закрывается, показываем окно входа
        this->show();
        // Очищаем поля
        ui->line_1->clear();
        ui->line_2->clear();
        // Сбрасываем флаг
        m_loginInProgress = false;
    });

    // Показываем второе окно
    secondWindow->show();
    qDebug() << "SecondWindow показан";
}
