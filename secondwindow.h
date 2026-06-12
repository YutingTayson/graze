#ifndef SECONDWINDOW_H
#define SECONDWINDOW_H

#include <QMainWindow>
#include <QPoint>
#include <QPushButton>
#include <QLabel>
#include <QFrame>
#include <QVector>
#include <QPropertyAnimation>

namespace Ui {
class SecondWindow;
}

class Block;
class ImageFinder;  // ДОБАВЛЯЕМ ПРЕДВАРИТЕЛЬНОЕ ОБЪЯВЛЕНИЕ

// Структура для переключателя
struct ToggleButton {
    QPushButton* button;
    QLabel* circle;
    bool* active;
    int position;
};

// Структура для слайдера
struct SliderConfig {
    QFrame* container;
    QFrame* track;
    QFrame* fill;
    QLabel* handle;
    QLabel* valueLabel;
    int maxValue;
    int* value;
    bool isDragging;
    QPoint dragStartPos;
    int dragStartValue;
};

class SecondWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit SecondWindow(QWidget *parent = nullptr);
    ~SecondWindow();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    bool eventFilter(QObject *obj, QEvent *event) override;

private slots:
    void onStartButtonClicked();

private:
    // Инициализация
    void initializeWindow();
    void initializeComponents();

    // Настройка компонентов
    void setupLogo();
    void setupSettingsButton();
    void setupResourcesButton();
    void setupSidebarButtons();
    void setupSearchPanel();
    void setupResourceIcons();
    void setupResourceTexts();
    void setupToggleButtons();
    void setupSliders();
    void setupStartButton();
    void setupConnections();

    // Работа с иконками
    void loadIcon(QLabel* label, const QString& imageName, const QSize& size);

    // Создание слайдеров
    void createSlider(QFrame* container, QLabel* valueLabel, int* value, int maxValue, const QString& name);

    // Обновление состояний
    void updateToggleButton(const ToggleButton& toggle, bool active);
    void updateToggleCircle(QLabel* circle, bool active);
    void updateSliderPosition(SliderConfig& config, int value);
    int getSliderValueFromPosition(const SliderConfig& config, int x);

    // Обработчики событий
    void onToggleButtonClicked(const ToggleButton& toggle);
    bool handleSidebarButtonEvent(QLabel* label, QEvent* event);
    bool handleSliderEvent(SliderConfig& config, QObject* obj, QEvent* event);
    void setActiveSidebarButton(QLabel* button);

    Ui::SecondWindow *ui;
    Block *m_block;
    ImageFinder *m_imageFinder;  // ДОБАВЛЯЕМ ЭТУ СТРОЧКУ
    QPoint m_dragPosition;
    bool m_isRunning;  // Добавляем состояние работы

    // Состояния переключателей
    bool m_woodButtonActive;
    bool m_cornButtonActive;
    bool m_stoneButtonActive;
    bool m_goldButtonActive;

    // Коллекции виджетов
    QVector<QLabel*> m_sidebarLabels;
    QLabel* m_activeSidebarButton;
    QVector<ToggleButton> m_toggleButtons;
    QVector<SliderConfig> m_sliderConfigs;
    QVector<QPropertyAnimation*> m_animations;

    // Слайдеры
    int m_sliderValue;
    int m_woodpliteSliderValue;
    int m_cornsSliderValue;
    int m_cornpliteSliderValue;
    int m_stonesSliderValue;
    int m_stonepliteSliderValue;
    int m_goldsSliderValue;
    int m_goldpliteSliderValue;
};

#endif // SECONDWINDOW_H
