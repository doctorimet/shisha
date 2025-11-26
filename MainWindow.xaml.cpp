#include "pch.h"
#include "MainWindow.xaml.h"
#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif
#include "EventsEditor.xaml.h"

#include <cstdlib>    // wcstol
#include <algorithm>  // min/max

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Media;
using namespace Microsoft::UI::Xaml::Shapes;
using namespace Microsoft::UI::Xaml::Controls;
using namespace Microsoft::UI::Dispatching;

namespace winrt::VirusSimulator::implementation
{
    MainWindow::MainWindow()
        : m_isRunning(false)
        , m_currentSpeed(1)
    {
        InitializeComponent();
    }

    void MainWindow::InitializeSimulation(const WorldParameters& worldParams, const Virus& virus)
    {
        m_simulation = std::make_unique<Simulation>();
        m_simulation->initialize(worldParams, virus);

        auto queue = DispatcherQueue();
        m_timer = queue.CreateTimer();

        m_timer.Interval(std::chrono::milliseconds(1000));

        m_timer.Tick([this](auto&&, auto&&) {
            OnTimerTick();
            });

        UpdateUI();
    }

    void MainWindow::PlayPauseButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        if (m_isRunning)
        {
            StopSimulationLoop();
        }
        else
        {
            StartSimulationLoop();
        }
    }

    void MainWindow::SpeedButton_Click(IInspectable const& sender, RoutedEventArgs const&)
    {
        // Разбор тега кнопки в int (устойчиво к строковому Tag="1" и IReference<int>)
        try
        {
            auto button = sender.as<Button>();
            int tag = m_currentSpeed;
            bool parsed = false;

            // Попробуем сразу распаковать int (если Tag установлен как числовой)
            try
            {
                tag = unbox_value<int>(button.Tag());
                parsed = true;
            }
            catch (winrt::hresult_error const&)
            {
                // Не числовой IPropertyValue — пробуем строку
                try
                {
                    auto s = unbox_value<hstring>(button.Tag());
                    if (!s.empty())
                    {
                        long v = std::wcstol(s.c_str(), nullptr, 10);
                        if (v != 0 || s == L"0")
                        {
                            tag = static_cast<int>(v);
                            parsed = true;
                        }
                    }
                }
                catch (winrt::hresult_error const&)
                {
                    // игнорируем — попробуем IReference<int> ниже
                }
            }

            if (!parsed)
            {
                if (auto intRef = button.Tag().try_as<winrt::Windows::Foundation::IReference<int>>())
                {
                    tag = intRef.Value();
                    parsed = true;
                }
            }

            // Нормализация и ограничение допустимого диапазона
            tag = (std::max)(1, (std::min)(3, tag));
            m_currentSpeed = tag;

            // Защита: m_simulation может быть ещё не создана
            if (m_simulation)
            {
                try
                {
                    m_simulation->setSpeed(tag);
                }
                catch (...) { /* можно логировать при необходимости */ }
            }

            // Обновляем подсветку кнопок
            auto setBg = [](Button const& b, bool active) {
                b.Background(active ? SolidColorBrush(Microsoft::UI::Colors::LightBlue()) : SolidColorBrush(Microsoft::UI::Colors::Transparent()));
            };

            setBg(Speed1Button(), tag == 1);
            setBg(Speed2Button(), tag == 2);
            setBg(Speed3Button(), tag == 3);
        }
        catch (winrt::hresult_error const&)
        {
            // Перехватываем неожиданные ошибки приведения sender -> Button
            // Можно логировать для отладки
        }
    }

    void MainWindow::MenuButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        // Handled by Flyout in XAML
    }

    void MainWindow::EditEventsButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        auto eventsEditor = make<EventsEditor>();
        eventsEditor.as<EventsEditor>()->SetEventProbabilities(m_simulation->getEventProbabilities());
        eventsEditor.as<Window>().Activate();
    }

    void MainWindow::StartSimulationLoop()
    {
        m_isRunning = true;
        m_simulation->start();
        m_timer.Start();

        PlayPauseButton().Content(box_value(L"⏸"));
    }

    void MainWindow::StopSimulationLoop()
    {
        m_isRunning = false;
        m_simulation->pause();
        m_timer.Stop();

        PlayPauseButton().Content(box_value(L"▶"));
    }

    void MainWindow::OnTimerTick()
    {
        if (!m_isRunning || !m_simulation)
            return;

        m_simulation->step();
        UpdateUI();
    }

    void MainWindow::UpdateUI()
    {
        UpdateStats();
        RenderMap();
        RenderChart();
    }

    void MainWindow::UpdateStats()
    {
        if (!m_simulation)
            return;

        auto stats = m_simulation->getCurrentStats();

        DateText().Text(to_hstring(m_simulation->getCurrentDate()));
        HealthyText().Text(to_hstring(stats.healthyCount));
        InfectedText().Text(to_hstring(stats.infectedCount));
        ImmuneText().Text(to_hstring(stats.immuneCount));
        DeadText().Text(to_hstring(stats.deadCount));
        R0Text().Text(to_hstring(stats.currentR0));

        TotalPopText().Text(to_hstring(stats.totalPopulation));
        HealthyCountText().Text(to_hstring(stats.healthyCount));
        InfectedCountText().Text(to_hstring(stats.infectedCount));

        // Собираем IVector<IInspectable> и заполняем элементами через box_value.
        try
        {
            auto measures = m_simulation->getActiveMeasures();
            auto measuresVec = single_threaded_vector<Windows::Foundation::IInspectable>();

            for (const auto& measure : measures)
            {
                measuresVec.Append(box_value(to_hstring(measure)));
            }

            ActiveMeasuresRepeater().ItemsSource(measuresVec);
        }
        catch (winrt::hresult_error const&)
        {
            // Защита от состояния, когда UI ещё не готов
        }
    }

    void MainWindow::RenderMap()
    {
        auto canvas = MapCanvas();
        canvas.Children().Clear();

        if (!m_simulation)
            return;

        auto& graph = m_simulation->getPopulationGraph();
        auto visData = graph.getVisualizationData();

        float scaleX = static_cast<float>(canvas.ActualWidth()) / m_simulation->getWorldParams().width;
        float scaleY = static_cast<float>(canvas.ActualHeight()) / m_simulation->getWorldParams().height;

        for (size_t i = 0; i < visData.positions.size(); i++)
        {
            auto [x, y] = visData.positions[i];
            auto status = visData.statuses[i];

            // Корректное создание Ellipse как экземпляра XAML-класса
            auto dot = Microsoft::UI::Xaml::Shapes::Ellipse();
            dot.Width(3.0);
            dot.Height(3.0);

            Windows::UI::Color color;
            switch (status)
            {
            case InfectionStatus::Healthy:
                color = Microsoft::UI::Colors::Green();
                break;
            case InfectionStatus::Exposed:
                color = Microsoft::UI::Colors::Yellow();
                break;
            case InfectionStatus::InfectedAsymptomatic:
            case InfectionStatus::InfectedSymptomatic:
                color = Microsoft::UI::Colors::Red();
                break;
            case InfectionStatus::Hospitalized:
            case InfectionStatus::Critical:
                color = Microsoft::UI::Colors::DarkRed();
                break;
            case InfectionStatus::Recovered:
                color = Microsoft::UI::Colors::LightGreen();
                break;
            case InfectionStatus::Immune:
                color = Microsoft::UI::Colors::Blue();
                break;
            case InfectionStatus::Dead:
                color = Microsoft::UI::Colors::Gray();
                break;
            }

            SolidColorBrush brush{ color };
            dot.Fill(brush);

            Canvas::SetLeft(dot, x * scaleX);
            Canvas::SetTop(dot, y * scaleY);

            canvas.Children().Append(dot);
        }
    }

    void MainWindow::RenderChart()
    {
        auto canvas = ChartCanvas();
        canvas.Children().Clear();

        if (!m_simulation)
            return;

        auto stats = m_simulation->getCurrentStats();
        int day = m_simulation->getCurrentDay();

        if (day < 2)
            return;
    }
    void MainWindow::MutationCheck_Changed(IInspectable const&, RoutedEventArgs const&)
    {
        try
        {
            auto mutationRateBox = MutationRateBox();
            if (mutationRateBox)
            {
                auto isChecked = MutationCheck().IsChecked();
                mutationRateBox.IsEnabled(isChecked ? isChecked.Value() : false);
            }
        }
        catch (winrt::hresult_error const&)
        {
            // Игнорируем ошибку - элемент может быть еще не создан
        }
    }
}