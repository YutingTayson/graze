#include "secondwindow.h"
#include "ui_secondwindow.h"
#include "block.h"
#include "imagefinder.h"
#include <QMouseEvent>
#include <QGraphicsDropShadowEffect>
#include <QPropertyAnimation>
#include <QEasingCurve>
#include <QPainter>
#include <QDebug>
#include <QMessageBox>
#include <QTimer>
#include <QApplication>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QLineEdit>
#include <QScreen>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

// ==================== СТИЛИ ====================

QString getLoginButtonStyle()
{
    return QString(R"(
        QPushButton {
            background-color: #0F0F0F;
            border: 1px solid #3D3838;
            border-radius: 5px;
            color: #FFFFFF;
            font-size: 14px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #1A1A1A;
            border: 1px solid #4D4848;
        }
        QPushButton:pressed {
            background-color: #080808;
        }
        QPushButton:disabled {
            background-color: #2A2A2A;
            color: #888888;
            border: 1px solid #333333;
        }
    )");
}

QString getStopButtonStyle()
{
    return QString(R"(
        QPushButton {
            background-color: #8B0000;
            border: 1px solid #FF0000;
            border-radius: 5px;
            color: #FFFFFF;
            font-size: 14px;
            font-weight: bold;
        }
        QPushButton:hover {
            background-color: #9B0000;
            border: 1px solid #FF3333;
        }
        QPushButton:pressed {
            background-color: #7B0000;
        }
        QPushButton:disabled {
            background-color: #5B0000;
            color: #CC8888;
            border: 1px solid #993333;
        }
    )");
}

QString getTransparentLabelStyle()
{
    return QString(R"(
        background-color: transparent;
        border: none;
        margin: 0px;
        padding: 0px;
    )");
}

QString getActiveButtonStyle()
{
    return QString(R"(
        background-color: rgba(255, 0, 0, 0.3);
        border: 2px solid rgba(255, 0, 0, 0.8);
        border-radius: 5px;
        margin: 0px;
        padding: 0px;
    )");
}

// ==================== КЛАСС SecondWindow ====================

SecondWindow::SecondWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::SecondWindow),
    m_block(new Block(this)),
    m_imageFinder(new ImageFinder(this)),
    m_dragPosition(0, 0),
    m_isRunning(false),
    m_woodButtonActive(true),
    m_cornButtonActive(true),
    m_stoneButtonActive(true),
    m_goldButtonActive(true),
    m_activeSidebarButton(nullptr),
    m_sliderValue(0),
    m_woodpliteSliderValue(0),
    m_cornsSliderValue(0),
    m_cornpliteSliderValue(0),
    m_stonesSliderValue(0),
    m_stonepliteSliderValue(0),
    m_goldsSliderValue(0),
    m_goldpliteSliderValue(0)
{
    ui->setupUi(this);
    initializeWindow();
    initializeComponents();

    // Подключаем сигналы imageFinder
    connect(m_imageFinder, &ImageFinder::imageFoundAndClicked, this, [this]() {
        QMessageBox::information(this, "Успех", "Изображение найдено и клик выполнен!");
    });

    connect(m_imageFinder, &ImageFinder::searchError, this, [this](const QString &error) {
        QMessageBox::warning(this, "Ошибка поиска", error);
    });
}

SecondWindow::~SecondWindow()
{
    // Останавливаем поиск изображения
    if (m_imageFinder && m_imageFinder->isSearching()) {
        m_imageFinder->stopSearch();
    }

    // Останавливаем все анимации
    for (QPropertyAnimation* anim : m_animations) {
        if (anim) {
            anim->stop();
            anim->deleteLater();
        }
    }

    delete ui;
}

// ==================== ИНИЦИАЛИЗАЦИЯ ====================

void SecondWindow::initializeWindow()
{
    setWindowTitle("Graze - Автофарм");
    setAttribute(Qt::WA_TranslucentBackground);
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);

    // Центрируем окно на экране
    QScreen *screen = QGuiApplication::primaryScreen();
    QRect screenGeometry = screen->availableGeometry();
    int x = (screenGeometry.width() - 900) / 2;
    int y = (screenGeometry.height() - 650) / 2;
    move(x, y);

    // Тень окна
    QGraphicsDropShadowEffect* shadow = new QGraphicsDropShadowEffect(this);
    shadow->setBlurRadius(25);
    shadow->setColor(QColor(0, 0, 0, 180));
    shadow->setOffset(0, 2);
    ui->centralwidget->setGraphicsEffect(shadow);
}

void SecondWindow::initializeComponents()
{
    setupLogo();
    setupSettingsButton();
    setupResourcesButton();
    setupSidebarButtons();
    setupSearchPanel();
    setupResourceIcons();
    setupResourceTexts();
    setupToggleButtons();
    setupSliders();
    setupStartButton();
    setupConnections();
}

// ==================== НАСТРОЙКА КОМПОНЕНТОВ ====================

void SecondWindow::setupLogo()
{
    QLabel* logoLabel = new QLabel(ui->logo1);
    logoLabel->setGeometry(0, 0, 35, 52);

    QPixmap pixmap(":/resources/icons/logo1.png");
    if (!pixmap.isNull()) {
        logoLabel->setPixmap(pixmap.scaled(35, 52, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        // Запасной вариант - красная буква G
        logoLabel->setText("<span style='color: #EF3B3B; font-size: 24px; font-weight: bold;'>G</span>");
        logoLabel->setAlignment(Qt::AlignCenter);
    }
    logoLabel->setAlignment(Qt::AlignCenter);
}

void SecondWindow::setupSettingsButton()
{
    QString settingsImagePath = ":/resources/icons/settingsButton.png";
    QPixmap settingsPixmap(settingsImagePath);

    if (!settingsPixmap.isNull()) {
        QPixmap scaledSettingsPixmap = settingsPixmap.scaled(37, 37, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        QIcon settingsIcon(scaledSettingsPixmap);
        ui->settingsButton->setIcon(settingsIcon);
        ui->settingsButton->setIconSize(QSize(37, 37));
        ui->settingsButton->setText("");
    } else {
        ui->settingsButton->setText("⚙");
        ui->settingsButton->setStyleSheet(
            "QPushButton {"
            "   color: #EF3B3B;"
            "   font-size: 20px;"
            "   font-weight: bold;"
            "   background: transparent;"
            "   border: none;"
            "}"
            "QPushButton:hover {"
            "   color: #FF5555;"
            "   background-color: rgba(239, 59, 59, 0.1);"
            "   border-radius: 5px;"
            "}"
            );
    }

    connect(ui->settingsButton, &QPushButton::clicked, this, [this]() {
        QMessageBox msgBox(this);
        msgBox.setWindowTitle("Информация");
        msgBox.setText("Graze - Автофарм для Rise of Kingdoms\n"
                       "Версия 1.0\n\n"
                       "Функции в разработке.");
        msgBox.setIcon(QMessageBox::Information);
        msgBox.exec();
    });
}

void SecondWindow::setupResourcesButton()
{
    QPixmap resursyPixmap(":/resources/icons/resursy_icon.png");
    if (!resursyPixmap.isNull()) {
        ui->buttonResursy->setIcon(QIcon(resursyPixmap.scaled(24, 24, Qt::KeepAspectRatio, Qt::SmoothTransformation)));
        ui->buttonResursy->setIconSize(QSize(24, 24));
        ui->buttonResursy->setText("  Ресурсы");
    }

    ui->buttonResursy->setStyleSheet(
        "QPushButton {"
        "   text-align: left;"
        "   padding-left: 12px;"
        "   border-radius: 5px;"
        "   border: none;"
        "   background-color: rgba(239, 59, 59, 0.1);"
        "   color: #EF3B3B;"
        "   font-size: 16px;"
        "   font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "   background-color: rgba(239, 59, 59, 0.2);"
        "}"
        "QPushButton:pressed {"
        "   background-color: rgba(239, 59, 59, 0.15);"
        "}"
        );

    connect(ui->buttonResursy, &QPushButton::clicked, this, [this]() {
        qDebug() << "Кнопка Ресурсы нажата";
    });
}

void SecondWindow::setupSidebarButtons()
{
    struct SidebarButtonConfig {
        QString name;
        QString imageName;
        QSize size;
        QString tooltip;
    };

    QVector<SidebarButtonConfig> buttons = {
        {"button1", "button2_1.png", QSize(33, 33), "Ресурсы"},
        {"button2", "button2_2.png", QSize(29, 29), "Герои"},
        {"button3", "button2_3.png", QSize(34, 34), "Войска"},
        {"button4", "button2_4.png", QSize(27, 27), "Здания"},
        {"button5", "button2_5.png", QSize(40, 40), "Исследования"},
        {"button6", "button2_6.png", QSize(38, 38), "Карта"},
        {"button7", "button2_7.png", QSize(35, 35), "Сражения"},
        {"button8", "button2_8.png", QSize(29, 29), "Альянс"},
        {"button9", "button2_9.png", QSize(28, 42), "События"},
        {"button10", "button2_10.png", QSize(35, 35), "Настройки"}
    };

    int y = 72;
    const int panelWidth = 71;
    const int buttonSize = 33;

    for (int i = 0; i < buttons.size(); i++) {
        QLabel* label = new QLabel(ui->leftPanel);
        label->setObjectName(buttons[i].name);

        int x = (panelWidth - buttonSize) / 2;

        label->setGeometry(x, y, buttonSize, buttonSize);

        QString imagePath = QString(":/resources/icons/%1").arg(buttons[i].imageName);
        QPixmap pixmap(imagePath);
        if (!pixmap.isNull()) {
            label->setPixmap(pixmap.scaled(buttons[i].size, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        } else {
            label->setText(QString::number(i + 1));
            label->setStyleSheet(
                "background-color: rgba(239, 59, 59, 0.2);"
                "color: #EF3B3B;"
                "font-weight: bold;"
                "font-size: 14px;"
                "border-radius: 5px;"
                "border: 1px dashed rgba(239, 59, 59, 0.5);"
                );
        }

        label->setAlignment(Qt::AlignCenter);
        label->setCursor(Qt::PointingHandCursor);
        label->setProperty("buttonNumber", i + 1);
        label->setToolTip(buttons[i].tooltip);
        label->installEventFilter(this);

        m_sidebarLabels.append(label);
        y += buttonSize + 7;
    }

    if (!m_sidebarLabels.isEmpty()) {
        setActiveSidebarButton(m_sidebarLabels.first());
    }
}

void SecondWindow::setupSearchPanel()
{
    QPixmap searchIcon(":/resources/icons/search_icon.png");
    if (!searchIcon.isNull()) {
        ui->searchIcon->setPixmap(searchIcon.scaled(16, 16, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        ui->searchIcon->setText("");
    } else {
        ui->searchIcon->setText("🔍");
        ui->searchIcon->setStyleSheet(
            "color: #888888;"
            "font-size: 14px;"
            "background: transparent;"
            );
    }

    ui->labelAutoFarm->setText(
        "<span style='color: #515359; font-weight: bold; font-size: 16px;'>Авто-фарм / </span>"
        "<span style='color: #EF3B3B; font-weight: bold; font-size: 16px;'>Ресурсы</span>"
        );

    ui->searchInput->setStyleSheet(
        "QLineEdit {"
        "   background: transparent;"
        "   border: none;"
        "   color: #AAAAAA;"
        "   font-size: 14px;"
        "   padding: 2px;"
        "}"
        "QLineEdit::placeholder {"
        "   color: #666666;"
        "}"
        "QLineEdit:focus {"
        "   color: #FFFFFF;"
        "}"
        );
}

void SecondWindow::setupResourceIcons()
{
    struct ResourceIcon {
        QLabel* widget;
        QString imageName;
        QSize size;
    };

    QVector<ResourceIcon> resourceIcons = {
        {ui->woodIcon, "wood.png", QSize(18, 18)},
        {ui->cornIcon, "corn.png", QSize(19, 28)},
        {ui->stoneIcon, "stone.png", QSize(25, 38)},
        {ui->goldIcon, "gold.png", QSize(23, 23)}
    };

    for (auto& icon : resourceIcons) {
        loadIcon(icon.widget, icon.imageName, icon.size);
    }

    QVector<QLabel*> marchIcons = {
        ui->marchIcon, ui->cornmarchIcon, ui->stonemarchIcon, ui->goldmarchIcon
    };

    for (QLabel* icon : marchIcons) {
        loadIcon(icon, "march.png", QSize(22, 22));
    }

    QVector<QLabel*> pliteIcons = {
        ui->woodpliteIcon, ui->cornpliteIcon, ui->stonepliteIcon, ui->goldpliteIcon
    };

    for (QLabel* icon : pliteIcons) {
        loadIcon(icon, "woodplite.png", QSize(22, 22));
    }
}

void SecondWindow::setupResourceTexts()
{
    if (ui->woodText) ui->woodText->setText("Дерево");
    if (ui->cornText) ui->cornText->setText("Кукуруза");
    if (ui->stoneText) ui->stoneText->setText("Камень");
    if (ui->goldText) ui->goldText->setText("Золото");

    if (ui->marchText) ui->marchText->setText("Количество маршей");
    if (ui->cornmarchText) ui->cornmarchText->setText("Количество маршей");
    if (ui->stonemarchText) ui->stonemarchText->setText("Количество маршей");
    if (ui->goldmarchText) ui->goldmarchText->setText("Количество маршей");

    if (ui->woodpliteText) ui->woodpliteText->setText("Уровень плиток");
    if (ui->cornpliteText) ui->cornpliteText->setText("Уровень плиток");
    if (ui->stonepliteText) ui->stonepliteText->setText("Уровень плиток");
    if (ui->goldpliteText) ui->goldpliteText->setText("Уровень плиток");

    if (ui->sliderValueLabel) ui->sliderValueLabel->setText("0");
    if (ui->woodpliteValueLabel) ui->woodpliteValueLabel->setText("0");
    if (ui->cornsliderValueLabel) ui->cornsliderValueLabel->setText("0");
    if (ui->cornpliteValueLabel) ui->cornpliteValueLabel->setText("0");
    if (ui->stonesliderValueLabel) ui->stonesliderValueLabel->setText("0");
    if (ui->stonepliteValueLabel) ui->stonepliteValueLabel->setText("0");
    if (ui->goldsValueLabel) ui->goldsValueLabel->setText("0");
    if (ui->goldpliteValueLabel) ui->goldpliteValueLabel->setText("0");
}

void SecondWindow::loadIcon(QLabel* label, const QString& imageName, const QSize& size)
{
    if (!label) return;

    QString imagePath = QString(":/resources/icons/%1").arg(imageName);
    QPixmap pixmap(imagePath);

    if (!pixmap.isNull()) {
        QPixmap scaledPixmap = pixmap.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        label->setPixmap(scaledPixmap);
        label->setAlignment(Qt::AlignCenter);
    } else {
        label->setText("?");
        label->setStyleSheet(
            "color: #EF3B3B;"
            "font-weight: bold;"
            "font-size: 10px;"
            "background: transparent;"
            );
    }
}

void SecondWindow::setupToggleButtons()
{
    QString toggleButtonStyle = QString(R"(
        QPushButton {
            background-color: %1;
            border-radius: 11px;
            border: none;
            margin: 0px;
            padding: 0px;
        }
        QPushButton:hover {
            background-color: %2;
        }
    )");

    if (ui->woodbutton) {
        ui->woodbutton->setStyleSheet(toggleButtonStyle.arg("#351717").arg("#452727"));
    }

    if (ui->cornbutton) {
        ui->cornbutton->setStyleSheet(toggleButtonStyle.arg("#351717").arg("#452727"));
    }

    if (ui->stonebutton) {
        ui->stonebutton->setStyleSheet(toggleButtonStyle.arg("#351717").arg("#452727"));
    }

    if (ui->goldbutton) {
        ui->goldbutton->setStyleSheet(toggleButtonStyle.arg("#351717").arg("#452727"));
    }

    struct ToggleButtonConfig {
        QPushButton* button;
        QLabel* circle;
        bool* activeState;
        QPoint position;
    };

    QVector<ToggleButtonConfig> configs = {
        {ui->woodbutton, ui->woodbuttonCircle, &m_woodButtonActive, QPoint(226, 30)},
        {ui->cornbutton, ui->cornbuttonCircle, &m_cornButtonActive, QPoint(226, 200)},
        {ui->stonebutton, ui->stonebuttonCircle, &m_stoneButtonActive, QPoint(511, 30)},
        {ui->goldbutton, ui->goldbuttonCircle, &m_goldButtonActive, QPoint(511, 200)}
    };

    for (const auto& config : configs) {
        ToggleButton toggle;
        toggle.button = config.button;
        toggle.circle = config.circle;
        toggle.active = config.activeState;
        toggle.position = 1;

        m_toggleButtons.append(toggle);

        QPropertyAnimation* anim = new QPropertyAnimation(this);
        anim->setTargetObject(toggle.circle);
        anim->setPropertyName("pos");
        anim->setDuration(150);
        anim->setEasingCurve(QEasingCurve::InOutQuad);
        m_animations.append(anim);

        connect(toggle.button, &QPushButton::clicked, this, [this, toggle]() mutable {
            onToggleButtonClicked(toggle);
        });

        if (toggle.circle) {
            toggle.circle->setCursor(Qt::PointingHandCursor);
            toggle.circle->installEventFilter(this);
        }

        updateToggleButton(toggle, *toggle.active);
    }
}

void SecondWindow::setupSliders()
{
    struct SliderSetup {
        QFrame* container;
        QLabel* valueLabel;
        int* value;
        int maxValue;
        QString name;
    };

    QVector<SliderSetup> sliderConfigs = {
        {ui->sliderContainer, ui->sliderValueLabel, &m_sliderValue, 5, "marchWood"},
        {ui->woodpliteSliderContainer, ui->woodpliteValueLabel, &m_woodpliteSliderValue, 8, "tileWood"},
        {ui->cornsliderContainer, ui->cornsliderValueLabel, &m_cornsSliderValue, 5, "marchCorn"},
        {ui->cornpliteSliderContainer, ui->cornpliteValueLabel, &m_cornpliteSliderValue, 8, "tileCorn"},
        {ui->stonesliderContainer, ui->stonesliderValueLabel, &m_stonesSliderValue, 5, "marchStone"},
        {ui->stonepliteSliderContainer, ui->stonepliteValueLabel, &m_stonepliteSliderValue, 8, "tileStone"},
        {ui->goldsSliderContainer, ui->goldsValueLabel, &m_goldsSliderValue, 5, "marchGold"},
        {ui->goldpliteSliderContainer, ui->goldpliteValueLabel, &m_goldpliteSliderValue, 8, "tileGold"}
    };

    for (const auto& config : sliderConfigs) {
        createSlider(config.container, config.valueLabel, config.value, config.maxValue, config.name);
    }
}

void SecondWindow::createSlider(QFrame* container, QLabel* valueLabel, int* value, int maxValue, const QString& name)
{
    if (!container) return;

    container->setStyleSheet("background: transparent; border: none;");

    QFrame* track = new QFrame(container);
    track->setObjectName(name + "Track");
    track->setGeometry(0, 11, 231, 7);
    track->setStyleSheet(
        "background-color: #23262D;"
        "border-radius: 3.5px;"
        "border: none;"
        );

    QFrame* fill = new QFrame(track);
    fill->setObjectName(name + "Fill");
    fill->setGeometry(0, 0, 0, 7);
    fill->setStyleSheet(
        "background-color: #EF3B3B;"
        "border-radius: 3.5px;"
        "border: none;"
        );

    QLabel* handle = new QLabel(container);
    handle->setObjectName(name + "Handle");
    handle->setGeometry(0, 7, 16, 16);
    handle->setCursor(Qt::PointingHandCursor);

    QPixmap handlePixmap(16, 16);
    handlePixmap.fill(Qt::transparent);
    QPainter painter(&handlePixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);
    painter.setBrush(QBrush(QColor("#FFFCFC")));
    painter.drawEllipse(0, 0, 15, 15);

    handle->setPixmap(handlePixmap);
    handle->setAlignment(Qt::AlignCenter);

    SliderConfig config;
    config.container = container;
    config.track = track;
    config.fill = fill;
    config.handle = handle;
    config.valueLabel = valueLabel;
    config.maxValue = maxValue;
    config.value = value;
    config.isDragging = false;
    config.dragStartPos = QPoint();
    config.dragStartValue = 0;

    m_sliderConfigs.append(config);

    handle->installEventFilter(this);
    track->installEventFilter(this);

    updateSliderPosition(config, 0);
}

void SecondWindow::setupStartButton()
{
    if (ui->startButton) {
        ui->startButton->setText("Запустить");
        ui->startButton->setStyleSheet(getLoginButtonStyle());
        ui->startButton->setCursor(Qt::PointingHandCursor);
        connect(ui->startButton, &QPushButton::clicked, this, &SecondWindow::onStartButtonClicked);
    }
}

void SecondWindow::setupConnections()
{
    connect(ui->searchInput, &QLineEdit::returnPressed, this, [this]() {
        QString searchText = ui->searchInput->text().trimmed();
        if (!searchText.isEmpty()) {
            QMessageBox msgBox(this);
            msgBox.setWindowTitle("Поиск");
            msgBox.setText(QString("Поиск: %1\n(Функция в разработке)").arg(searchText));
            msgBox.exec();
            ui->searchInput->clear();
        }
    });
}

// ==================== ОБНОВЛЕНИЕ СОСТОЯНИЙ ====================

void SecondWindow::updateToggleButton(const ToggleButton& toggle, bool active)
{
    if (!toggle.button || !toggle.circle) return;

    int startX = toggle.button->x();
    int buttonWidth = toggle.button->width();
    int circleWidth = 21;

    int circleX = active ? (startX + buttonWidth - circleWidth - 2) : (startX + 2);
    int circleY = toggle.circle->y();

    for (int i = 0; i < m_toggleButtons.size(); i++) {
        if (m_toggleButtons[i].button == toggle.button && i < m_animations.size()) {
            QPropertyAnimation* anim = m_animations[i];
            anim->stop();
            anim->setStartValue(toggle.circle->pos());
            anim->setEndValue(QPoint(circleX, circleY));
            anim->start();
            break;
        }
    }

    QString color = active ? "#351717" : "#17181B";
    toggle.button->setStyleSheet(
        QString("QPushButton {"
                "background-color: %1;"
                "border-radius: 11px;"
                "border: none;"
                "margin: 0px;"
                "padding: 0px;"
                "}"
                "QPushButton:hover {"
                "background-color: %2;"
                "}")
            .arg(color)
            .arg(active ? "#452727" : "#27282B")
        );

    updateToggleCircle(toggle.circle, active);
}

void SecondWindow::updateToggleCircle(QLabel* circle, bool active)
{
    if (!circle) return;

    QPixmap pixmap(21, 21);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);

    // Просто один плоский круг - БЕЗ БЛИКА
    painter.setPen(Qt::NoPen);
    painter.setBrush(QBrush(active ? QColor("#EF3B3B") : QColor("#666666")));
    painter.drawEllipse(0, 0, 20, 20);

    circle->setPixmap(pixmap);
}

void SecondWindow::updateSliderPosition(SliderConfig& config, int value)
{
    if (!config.fill || !config.handle || !config.value) return;

    *config.value = qBound(0, value, config.maxValue);

    int trackWidth = 231;
    int segmentWidth = trackWidth / config.maxValue;
    int handleX = (*config.value) * segmentWidth;
    handleX = qMin(handleX, trackWidth - 16);

    config.handle->move(handleX, 7);
    config.fill->setGeometry(0, 0, handleX + 8, 7);

    if (config.valueLabel) {
        config.valueLabel->setText(QString::number(*config.value));
        config.valueLabel->setStyleSheet(
            "background-color: transparent;"
            "border: none;"
            "color: #FFFCFC;"
            "font-size: 16px;"
            "font-weight: bold;"
            "text-align: center;"
            );
    }
}

int SecondWindow::getSliderValueFromPosition(const SliderConfig& config, int x)
{
    int trackWidth = 231;
    float positionRatio = (float)x / trackWidth;
    int value = qRound(positionRatio * config.maxValue);
    return qBound(0, value, config.maxValue);
}

// ==================== ОСНОВНЫЕ ОБРАБОТЧИКИ СОБЫТИЙ ====================

void SecondWindow::onStartButtonClicked()
{
    if (!m_isRunning) {
        // === РЕЖИМ ЗАПУСКА ===
        qDebug() << "=== ЗАПУСК ЗАХВАТА ОКНА ===";

        // Отключаем кнопку на время операции
        ui->startButton->setEnabled(false);
        ui->startButton->setText("Поиск игры...");
        QApplication::processEvents();

        // Захватываем окно игры
        if (m_block->captureGameWindow()) {
            QString title = m_block->getWindowTitle();

            // Скрываем кнопки управления
            if (m_block->hideWindowControls()) {
                // Меняем состояние
                m_isRunning = true;

                // Обновляем интерфейс
                ui->startButton->setText("Остановить");
                ui->startButton->setStyleSheet(getStopButtonStyle());

                // ЗАПУСКАЕМ ПОИСК ИЗОБРАЖЕНИЯ ПОСЛЕ ЗАХВАТА
                HWND gameWindow = m_block->getGameWindowHandle();
                if (gameWindow) {
                    QString poiskImagePath = ":/resources/icons/poisk.png";
                    m_imageFinder->startSearch(gameWindow, poiskImagePath, 500, 0.9);
                    qDebug() << "Поиск изображения poisk.png запущен";
                }

                QMessageBox msgBox(this);
                msgBox.setWindowTitle("Захват запущен");
                msgBox.setText(QString("Окно игры захвачено!\n\n"
                                       "🎮 <b>%1</b>\n\n"
                                       "Кнопки управления скрыты:\n"
                                       "• ❌ Закрыть\n"
                                       "• ➖ Свернуть\n"
                                       "• ⛶ Развернуть\n\n"
                                       "Начинаю поиск изображения poisk.png...").arg(title));
                msgBox.exec();

                qDebug() << "=== ЗАХВАТ ЗАПУЩЕН ===";
            } else {
                ui->startButton->setText("Запустить");
                ui->startButton->setStyleSheet(getLoginButtonStyle());

                QMessageBox msgBox(this);
                msgBox.setWindowTitle("Ошибка");
                msgBox.setText("Не удалось скрыть кнопки управления!\n"
                               "Окно найдено, но стиль не изменен.");
                msgBox.setIcon(QMessageBox::Warning);
                msgBox.exec();
            }
        } else {
            ui->startButton->setText("Запустить");
            ui->startButton->setStyleSheet(getLoginButtonStyle());

            QMessageBox msgBox(this);
            msgBox.setWindowTitle("Окно не найдено");
            msgBox.setText("Окно Rise of Kingdoms не найдено!\n\n"
                           "Что делать:\n"
                           "1. Запустите игру\n"
                           "2. Сделайте окно активным (кликните по нему)\n"
                           "3. Нажмите кнопку еще раз");
            msgBox.setIcon(QMessageBox::Warning);
            msgBox.exec();
        }

        // Включаем кнопку обратно
        ui->startButton->setEnabled(true);

    } else {
        // === РЕЖИМ ОСТАНОВКИ ===
        qDebug() << "=== ОСТАНОВКА ЗАХВАТА ===";

        // Отключаем кнопку на время операции
        ui->startButton->setEnabled(false);
        ui->startButton->setText("Восстановление...");
        QApplication::processEvents();

        // ОСТАНАВЛИВАЕМ ПОИСК ИЗОБРАЖЕНИЯ
        if (m_imageFinder->isSearching()) {
            m_imageFinder->stopSearch();
            qDebug() << "Поиск изображения остановлен";
        }

        // Восстанавливаем кнопки управления
        if (m_block->showWindowControls()) {
            // Меняем состояние
            m_isRunning = false;

            // Обновляем интерфейс
            ui->startButton->setText("Запустить");
            ui->startButton->setStyleSheet(getLoginButtonStyle());

            QString title = m_block->getWindowTitle();

            QMessageBox msgBox(this);
            msgBox.setWindowTitle("Захват остановлен");
            msgBox.setText(QString("Кнопки управления восстановлены!\n\n"
                                   "🎮 <b>%1</b>\n\n"
                                   "Восстановлены кнопки:\n"
                                   "• ✅ Закрыть\n"
                                   "• ✅ Свернуть\n"
                                   "• ✅ Развернуть").arg(title));
            msgBox.exec();

            qDebug() << "=== ЗАХВАТ ОСТАНОВЛЕН ===";
        } else {
            ui->startButton->setText("Остановить");
            ui->startButton->setStyleSheet(getStopButtonStyle());

            QMessageBox msgBox(this);
            msgBox.setWindowTitle("Ошибка");
            msgBox.setText("Не удалось восстановить кнопки управления!");
            msgBox.setIcon(QMessageBox::Warning);
            msgBox.exec();
        }

        // Включаем кнопку обратно
        ui->startButton->setEnabled(true);
    }
}

void SecondWindow::onToggleButtonClicked(const ToggleButton& toggle)
{
    if (!toggle.active || !toggle.button || !toggle.circle) return;

    int index = -1;
    for (int i = 0; i < m_toggleButtons.size(); i++) {
        if (m_toggleButtons[i].button == toggle.button) {
            index = i;
            break;
        }
    }

    if (index >= 0) {
        *m_toggleButtons[index].active = !(*m_toggleButtons[index].active);
        updateToggleButton(m_toggleButtons[index], *m_toggleButtons[index].active);

        qDebug() << "Toggle button clicked. Active:" << *m_toggleButtons[index].active;
    }
}

// ==================== EVENT FILTER ====================

bool SecondWindow::eventFilter(QObject *obj, QEvent *event)
{
    for (QLabel* label : m_sidebarLabels) {
        if (obj == label) {
            return handleSidebarButtonEvent(label, event);
        }
    }

    for (const auto& toggle : m_toggleButtons) {
        if (obj == toggle.circle && event->type() == QEvent::MouseButtonPress) {
            onToggleButtonClicked(toggle);
            return true;
        }
    }

    for (SliderConfig& config : m_sliderConfigs) {
        if (obj == config.handle || obj == config.track) {
            return handleSliderEvent(config, obj, event);
        }
    }

    return QMainWindow::eventFilter(obj, event);
}

bool SecondWindow::handleSidebarButtonEvent(QLabel* label, QEvent* event)
{
    if (event->type() == QEvent::MouseButtonPress) {
        if (m_activeSidebarButton != label) {
            setActiveSidebarButton(label);

            int buttonNumber = label->property("buttonNumber").toInt();
            if (buttonNumber == 1) {
                ui->labelAutoFarm->setText(
                    "<span style='color: #515359; font-weight: bold; font-size: 16px;'>"
                    "Авто-фарм / </span>"
                    "<span style='color: #EF3B3B; font-weight: bold; font-size: 16px;'>"
                    "Ресурсы</span>"
                    );
            }

            QPropertyAnimation* anim = new QPropertyAnimation(label, "geometry");
            anim->setDuration(100);
            anim->setKeyValueAt(0, label->geometry());
            anim->setKeyValueAt(0.5, label->geometry().adjusted(-2, -2, 2, 2));
            anim->setKeyValueAt(1, label->geometry());
            anim->start(QAbstractAnimation::DeleteWhenStopped);
        }
        return true;
    }

    else if (event->type() == QEvent::Enter) {
        if (m_activeSidebarButton != label) {
            label->setStyleSheet(
                "background-color: rgba(255, 255, 255, 0.1);"
                "border-radius: 5px;"
                "margin: 0px;"
                "padding: 0px;"
                );
        }
        return true;
    }

    else if (event->type() == QEvent::Leave) {
        if (m_activeSidebarButton != label) {
            label->setStyleSheet(getTransparentLabelStyle());
        }
        return true;
    }

    return false;
}

bool SecondWindow::handleSliderEvent(SliderConfig& config, QObject* obj, QEvent* event)
{
    if (!config.handle || !config.track || !config.value) return false;

    if (obj == config.handle) {
        if (event->type() == QEvent::MouseButtonPress) {
            config.isDragging = true;
            QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
            config.dragStartPos = mouseEvent->globalPosition().toPoint();
            config.dragStartValue = *config.value;
            config.handle->setCursor(Qt::ClosedHandCursor);
            return true;
        }
        else if (event->type() == QEvent::MouseMove && config.isDragging) {
            QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
            QPoint globalPos = mouseEvent->globalPosition().toPoint();
            QPoint delta = globalPos - config.dragStartPos;

            QPoint trackPos = config.track->mapFromGlobal(globalPos);
            int newX = trackPos.x() - 8;

            newX = qBound(0, newX, 231 - 16);

            int newValue = getSliderValueFromPosition(config, newX);
            if (newValue != *config.value) {
                updateSliderPosition(config, newValue);
            }

            config.dragStartPos = globalPos;
            return true;
        }
        else if (event->type() == QEvent::MouseButtonRelease && config.isDragging) {
            config.isDragging = false;
            config.handle->setCursor(Qt::PointingHandCursor);
            return true;
        }
    }
    else if (obj == config.track && event->type() == QEvent::MouseButtonPress) {
        QMouseEvent* mouseEvent = static_cast<QMouseEvent*>(event);
        QPoint localPos = mouseEvent->position().toPoint();
        int newValue = getSliderValueFromPosition(config, localPos.x());
        updateSliderPosition(config, newValue);

        QPropertyAnimation* anim = new QPropertyAnimation(config.handle, "pos");
        anim->setDuration(150);
        anim->setEasingCurve(QEasingCurve::OutCubic);
        anim->setStartValue(config.handle->pos());

        int handleX = qMin(localPos.x() - 8, 231 - 16);
        anim->setEndValue(QPoint(handleX, 7));
        anim->start(QAbstractAnimation::DeleteWhenStopped);

        return true;
    }

    return false;
}

void SecondWindow::setActiveSidebarButton(QLabel* button)
{
    for (QLabel* label : m_sidebarLabels) {
        label->setStyleSheet(getTransparentLabelStyle());
    }

    button->setStyleSheet(getActiveButtonStyle());
    m_activeSidebarButton = button;
}

// ==================== ПЕРЕТАСКИВАНИЕ ОКНА ====================

void SecondWindow::mousePressEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        m_dragPosition = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
    }
}

void SecondWindow::mouseMoveEvent(QMouseEvent *event)
{
    if (event->buttons() & Qt::LeftButton) {
        QPoint newPos = event->globalPosition().toPoint() - m_dragPosition;

        QScreen *screen = QGuiApplication::screenAt(event->globalPosition().toPoint());
        if (screen) {
            QRect screenGeometry = screen->availableGeometry();
            newPos.setX(qMax(screenGeometry.left(), qMin(newPos.x(),
                                                         screenGeometry.right() - width())));
            newPos.setY(qMax(screenGeometry.top(), qMin(newPos.y(),
                                                        screenGeometry.bottom() - height())));
        }

        move(newPos);
        event->accept();
    }
}
